#include "ui/stage_host.h"

#include "log.h"

#include <algorithm>
#include <utility>

namespace atrium {

namespace {

StageHost* g_stageHost = nullptr;

std::wstring HostStatePath()
{
    std::wstring path = SettingsPath();
    return path.substr(0, path.find_last_of(L'\\')) + L"\\stage.json";
}

void CALLBACK OnStageWinEvent(HWINEVENTHOOK, DWORD event, HWND h, LONG object, LONG, DWORD, DWORD)
{
    if (object != OBJID_WINDOW || !h || !g_stageHost)
        return;
    if (event == EVENT_SYSTEM_MINIMIZESTART)
        g_stageHost->OnMinimized(h);
    else
        g_stageHost->OnMoveSize(h, event == EVENT_SYSTEM_MOVESIZESTART);
}

} // namespace

StageHost::StageHost(HINSTANCE instance, TaskModel& tasks) : instance_(instance), tasks_(tasks) { LoadFromDisk(); }

StageHost::~StageHost()
{
    if (g_stageHost == this)
        g_stageHost = nullptr;
    if (minimizeHook_)
        UnhookWinEvent(minimizeHook_);
    if (moveHook_)
        UnhookWinEvent(moveHook_);
}

void StageHost::OnMinimized(HWND window)
{
    for (const auto& stage : stages_) {
        if (stage->OwnsMinimize(window)) {
            stage->Minimized(window);
            return;
        }
    }
}

void StageHost::OnMoveSize(HWND window, bool start)
{
    for (const auto& stage : stages_)
        stage->MoveSize(window, start);
}

void StageHost::SyncHooks()
{
    const bool wantMin = enabled_ && minimizeToStrip_;
    const bool wantMove = enabled_ && dragMerge_;
    if (wantMin && !minimizeHook_) {
        g_stageHost = this;
        minimizeHook_ = SetWinEventHook(EVENT_SYSTEM_MINIMIZESTART, EVENT_SYSTEM_MINIMIZESTART, nullptr, OnStageWinEvent, 0, 0,
                                        WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    } else if (!wantMin && minimizeHook_) {
        UnhookWinEvent(minimizeHook_);
        minimizeHook_ = nullptr;
    }
    if (wantMove && !moveHook_) {
        g_stageHost = this;
        moveHook_ = SetWinEventHook(EVENT_SYSTEM_MOVESIZESTART, EVENT_SYSTEM_MOVESIZEEND, nullptr, OnStageWinEvent, 0, 0,
                                    WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    } else if (!wantMove && moveHook_) {
        UnhookWinEvent(moveHook_);
        moveHook_ = nullptr;
    }
}

void StageHost::LoadFromDisk()
{
    const std::wstring text = ReadTextFile(HostStatePath());
    StageHostSavedState parsed;
    if (!ParseStageHostStateJson(text, parsed))
        return;
    savedJson_ = text;
    savedByDisplay_ = std::move(parsed.byDisplay);
    legacyState_ = std::move(parsed.legacy);
}

void StageHost::SaveToDisk()
{
    for (const auto& stage : stages_) {
        const std::wstring& id = stage->DisplayId();
        if (id.empty())
            continue;
        StageDisplaySavedState state = stage->ExportState();
        if (state.Empty())
            savedByDisplay_.erase(id);
        else
            savedByDisplay_[id] = std::move(state);
    }
    const std::wstring path = HostStatePath();
    if (!SaveStageState(SerializeStageHostStateJson(savedByDisplay_), savedJson_, [&](const std::wstring& text) { return WriteTextFile(path, text); }))
        Log(L"stage: could not write %s", path.c_str());
}

void StageHost::ApplyParamsToStage(StageManager& stage, bool onRight) const
{
    stage.SetOnRight(onRight);
    stage.SetBarEdge(barEdge_);
    stage.SetAutoHide(autoHide_);
    stage.SetMinimizeToStrip(minimizeToStrip_);
    stage.SetDragMerge(dragMerge_);
    stage.SetExcluded(excluded_);
    stage.SetCloseButton(closeButton_);
    stage.SetScrollWrap(scrollWrap_);
    stage.SetNotFullscreen(notFullscreen_);
    stage.SetAvoid(avoid_);
}

void StageHost::ConfigureStage(StageManager& stage, const StageDisplayTarget& target, HMONITOR legacyMonitor)
{
    stage.onCoverSoon = [this](HMONITOR monitor) {
        if (onCoverSoon)
            onCoverSoon(monitor);
    };
    stage.onStateChanged = [this] {
        if (!suppressSave_)
            SaveToDisk();
    };
    stage.onWindowClaimed = [this, owner = &stage](HWND window) {
        for (const auto& other : stages_)
            if (other.get() != owner)
                other->ReleaseWindow(window);
    };
    if (auto it = savedByDisplay_.find(target.id); it != savedByDisplay_.end()) {
        stage.LoadState(it->second);
        savedByDisplay_.erase(it);
    } else if (legacyState_ && (displayMode_ == L"desktop" || target.monitor == legacyMonitor)) {
        stage.LoadState(*legacyState_);
        legacyState_.reset();
    }
    stage.SetMonitor(target.monitor);
    ApplyParamsToStage(stage, target.onRight);
    stage.SetEnabled(enabled_);
}

void StageHost::RetireStages(std::vector<std::unique_ptr<StageManager>>& retired)
{
    if (retired.empty())
        return;
    const bool prevSuppress = suppressSave_;
    suppressSave_ = true;
    for (const auto& stage : retired) {
        savedByDisplay_.erase(stage->DisplayId());
        stage->RestoreAll();
        stage->SignalSnapshotStop();
    }
    for (const auto& stage : retired)
        static_cast<void>(stage->WaitSnapshotStop(300));
    retired.clear();
    suppressSave_ = prevSuppress;
    SaveToDisk();
}

void StageHost::ApplySettings(const Settings& s, const std::vector<DisplayInfo>& displays)
{
    displayMode_ = s.stageDisplayMode;
    desktopDisplay_ = s.desktopDisplay;
    onRight_ = s.stageOnRight;
    outerEdge_ = s.stageOuterEdge;
    autoHide_ = s.stageAutoHide;
    minimizeToStrip_ = s.stageMinimize;
    dragMerge_ = s.stageDragMerge;
    avoid_ = s.stageAvoid;
    closeButton_ = s.stageCloseButton;
    scrollWrap_ = s.stageScrollWrap;
    notFullscreen_ = s.stageNotFullscreen;
    excluded_ = s.stageExcluded;
    const bool enabledChanged = !applied_ || (s.stageManager != enabled_);
    applied_ = true;
    enabled_ = s.stageManager;
    SyncHooks();
    SyncDisplays(displays, false);
    if (!enabled_ && enabledChanged) {
        savedByDisplay_.clear();
        legacyState_.reset();
        SaveToDisk();
    }
}

void StageHost::SyncDisplays(const std::vector<DisplayInfo>& displays, bool refresh)
{
    const std::vector<StageDisplayTarget> targets = ResolveStageDisplayTargets(displays, displayMode_, desktopDisplay_, onRight_, outerEdge_);
    const HMONITOR legacyMonitor = ResolveDisplay(displays, desktopDisplay_);
    std::vector<std::unique_ptr<StageManager>> next;
    std::vector<std::unique_ptr<StageManager>> retired;
    next.reserve(targets.size());
    bool topologyChanged = false;

    for (const StageDisplayTarget& target : targets) {
        auto found = std::ranges::find_if(stages_, [&](const auto& s) { return s && s->DisplayId() == target.id; });
        if (found != stages_.end()) {
            std::unique_ptr<StageManager> existing = std::move(*found);
            ApplyParamsToStage(*existing, target.onRight);
            existing->SetMonitor(target.monitor, refresh);
            existing->SetEnabled(enabled_);
            next.push_back(std::move(existing));
        } else {
            auto created = std::make_unique<StageManager>(instance_, tasks_, target.id);
            ConfigureStage(*created, target, legacyMonitor);
            next.push_back(std::move(created));
            topologyChanged = true;
        }
    }
    for (auto& old : stages_) {
        if (old) {
            retired.push_back(std::move(old));
            topologyChanged = true;
        }
    }
    stages_ = std::move(next);
    RetireStages(retired);
    if (topologyChanged && enabled_)
        Log(L"stage: managing %zu display(s) (%s)", stages_.size(), displayMode_.c_str());
}

void StageHost::SetBarEdge(BarEdge edge)
{
    barEdge_ = edge;
    for (const auto& stage : stages_)
        stage->SetBarEdge(edge);
}

bool StageHost::OwnsMinimize(HWND window) const
{
    return std::ranges::any_of(stages_, [window](const auto& s) { return s->OwnsMinimize(window); });
}

void StageHost::Update(const std::vector<TaskItem>& items)
{
    if (!enabled_)
        return;
    for (const auto& stage : stages_)
        stage->Update(items);
}

void StageHost::OpenInCurrentGroup(const std::wstring& app, const std::function<void()>& launch, HMONITOR targetMonitor)
{
    if (!enabled_ || app.empty() || Excluded(app))
        return;
    StageManager* picked = nullptr;
    if (targetMonitor) {
        for (const auto& stage : stages_) {
            if (stage->Monitor() == targetMonitor) {
                picked = stage.get();
                break;
            }
        }
    }
    if (!picked && !stages_.empty())
        picked = stages_.front().get();
    if (picked)
        picked->OpenInCurrentGroup(app, launch);
    else if (launch)
        launch();
    else
        tasks_.Launch(app);
}

int StageHost::StageSideOnMonitor(HMONITOR monitor) const
{
    if (!enabled_ || !monitor)
        return 0;
    for (const auto& stage : stages_)
        if (stage->Monitor() == monitor)
            return stage->OnRight() ? 1 : -1;
    return 0;
}

void StageHost::RestoreAll()
{
    suppressSave_ = true;
    for (const auto& stage : stages_)
        stage->RestoreAll();
    suppressSave_ = false;
    savedByDisplay_.clear();
    legacyState_.reset();
    SaveToDisk();
}

void StageHost::SignalSnapshotStop()
{
    for (const auto& stage : stages_)
        stage->SignalSnapshotStop();
}

bool StageHost::WaitSnapshotStop(DWORD timeoutMs) const
{
    const ULONGLONG deadline = GetTickCount64() + timeoutMs;
    return std::ranges::all_of(stages_, [deadline](const std::unique_ptr<StageManager>& stage) {
        const ULONGLONG now = GetTickCount64();
        const DWORD rem = now < deadline ? static_cast<DWORD>(deadline - now) : 0;
        return stage->WaitSnapshotStop(rem);
    });
}

} // namespace atrium
