// Pure multi-monitor Stage Manager topology, side-resolution, and state JSON helpers.
#pragma once

#include "shell/displays.h"

#include <windows.h>
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Foundation.Collections.h>

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace atrium {

struct StageDisplayTarget {
    std::wstring id;
    HMONITOR monitor = nullptr;
    bool onRight = false;
};

struct StageSavedWindow {
    uintptr_t hwnd = 0;
    std::wstring key;
};

struct StageDisplaySavedState {
    std::vector<StageSavedWindow> parked;
    std::vector<std::vector<std::wstring>> sets;

    bool Empty() const { return parked.empty() && sets.empty(); }
};

struct StageHostSavedState {
    std::unordered_map<std::wstring, StageDisplaySavedState> byDisplay;
    std::optional<StageDisplaySavedState> legacy;
};

// Picks the outer edge for displays arranged side by side when `outerEdge` is enabled;
// single displays, middle displays, and stacked displays fall back to `defaultOnRight`.
inline bool ResolveStageSideForDisplay(const std::vector<DisplayInfo>& displays, size_t index, bool defaultOnRight, bool outerEdge)
{
    if (!outerEdge || index >= displays.size())
        return defaultOnRight;
    const RECT& self = displays[index].bounds;
    bool hasLeft = false;
    bool hasRight = false;
    for (size_t i = 0; i < displays.size(); ++i) {
        if (i == index)
            continue;
        const RECT& other = displays[i].bounds;
        if (std::min(self.bottom, other.bottom) <= std::max(self.top, other.top))
            continue;
        if (other.left < self.left && other.right <= self.left + 8)
            hasLeft = true;
        if (other.right > self.right && other.left >= self.right - 8)
            hasRight = true;
    }
    if (hasLeft && !hasRight)
        return true;
    if (!hasLeft && hasRight)
        return false;
    return defaultOnRight;
}

inline std::vector<StageDisplayTarget> ResolveStageDisplayTargets(const std::vector<DisplayInfo>& displays, const std::wstring& stageDisplayMode,
                                                                  const std::wstring& desktopDisplay, bool stageOnRight, bool stageOuterEdge)
{
    std::vector<StageDisplayTarget> targets;
    if (displays.empty())
        return targets;
    if (stageDisplayMode == L"desktop") {
        auto picked = std::ranges::find_if(displays, [&](const DisplayInfo& d) { return !desktopDisplay.empty() && d.id == desktopDisplay; });
        if (picked == displays.end())
            picked = std::ranges::find_if(displays, [](const DisplayInfo& d) { return d.primary; });
        if (picked == displays.end())
            picked = displays.begin();
        targets.push_back({picked->id, picked->monitor, stageOnRight});
        return targets;
    }
    targets.reserve(displays.size());
    for (size_t i = 0; i < displays.size(); ++i)
        targets.push_back({displays[i].id, displays[i].monitor, ResolveStageSideForDisplay(displays, i, stageOnRight, stageOuterEdge)});
    return targets;
}

inline bool IsDesktopStowOnMonitor(HMONITOR stageMonitor, HMONITOR activeDesktopMonitor)
{
    return stageMonitor != nullptr && stageMonitor == activeDesktopMonitor;
}

inline StageDisplaySavedState ParseSingleStageState(const winrt::Windows::Data::Json::JsonObject& root)
{
    namespace json = winrt::Windows::Data::Json;
    StageDisplaySavedState state;
    if (root.HasKey(L"parked") && root.GetNamedValue(L"parked").ValueType() == json::JsonValueType::Array) {
        for (const auto& v : root.GetNamedArray(L"parked")) {
            if (v.ValueType() != json::JsonValueType::Object)
                continue;
            const auto o = v.GetObject();
            if (!o.HasKey(L"hwnd") || !o.HasKey(L"key") || o.GetNamedValue(L"hwnd").ValueType() != json::JsonValueType::Number ||
                o.GetNamedValue(L"key").ValueType() != json::JsonValueType::String)
                continue;
            const auto hwndVal = static_cast<uintptr_t>(o.GetNamedNumber(L"hwnd"));
            std::wstring key(o.GetNamedString(L"key"));
            if (hwndVal != 0 && !key.empty())
                state.parked.push_back({hwndVal, std::move(key)});
        }
    }
    if (root.HasKey(L"sets") && root.GetNamedValue(L"sets").ValueType() == json::JsonValueType::Array) {
        for (const auto& v : root.GetNamedArray(L"sets")) {
            if (v.ValueType() != json::JsonValueType::Array)
                continue;
            std::vector<std::wstring> raw;
            for (const auto& k : v.GetArray())
                if (k.ValueType() == json::JsonValueType::String)
                    raw.emplace_back(k.GetString());
            if (!raw.empty())
                state.sets.push_back(std::move(raw));
        }
    }
    return state;
}

inline bool ParseStageHostStateJson(const std::wstring& text, StageHostSavedState& out)
{
    namespace json = winrt::Windows::Data::Json;
    out = {};
    json::JsonObject root{nullptr};
    if (text.empty() || !json::JsonObject::TryParse(text, root))
        return false;
    if (root.HasKey(L"displays") && root.GetNamedValue(L"displays").ValueType() == json::JsonValueType::Object) {
        for (const auto& kv : root.GetNamedObject(L"displays")) {
            if (kv.Value().ValueType() != json::JsonValueType::Object)
                continue;
            StageDisplaySavedState ds = ParseSingleStageState(kv.Value().GetObject());
            if (!ds.Empty())
                out.byDisplay[std::wstring(kv.Key())] = std::move(ds);
        }
        return true;
    }
    StageDisplaySavedState legacy = ParseSingleStageState(root);
    if (!legacy.Empty())
        out.legacy = std::move(legacy);
    return true;
}

inline std::wstring SerializeStageHostStateJson(const std::unordered_map<std::wstring, StageDisplaySavedState>& byDisplay)
{
    namespace json = winrt::Windows::Data::Json;
    json::JsonObject displaysObj;
    std::vector<std::wstring> ids;
    ids.reserve(byDisplay.size());
    for (const auto& [id, st] : byDisplay)
        if (!id.empty() && !st.Empty())
            ids.push_back(id);
    std::ranges::sort(ids);
    for (const std::wstring& id : ids) {
        const StageDisplaySavedState& st = byDisplay.at(id);
        json::JsonArray parkedArr;
        for (const StageSavedWindow& w : st.parked) {
            json::JsonObject o;
            o.SetNamedValue(L"hwnd", json::JsonValue::CreateNumberValue(static_cast<double>(w.hwnd)));
            o.SetNamedValue(L"key", json::JsonValue::CreateStringValue(w.key));
            parkedArr.Append(o);
        }
        json::JsonArray setsArr;
        for (const auto& set : st.sets) {
            json::JsonArray keys;
            for (const std::wstring& k : set)
                keys.Append(json::JsonValue::CreateStringValue(k));
            setsArr.Append(keys);
        }
        json::JsonObject entry;
        entry.SetNamedValue(L"parked", parkedArr);
        entry.SetNamedValue(L"sets", setsArr);
        displaysObj.SetNamedValue(id, entry);
    }
    json::JsonObject root;
    root.SetNamedValue(L"version", json::JsonValue::CreateNumberValue(2));
    root.SetNamedValue(L"displays", displaysObj);
    return std::wstring(root.Stringify());
}

} // namespace atrium
