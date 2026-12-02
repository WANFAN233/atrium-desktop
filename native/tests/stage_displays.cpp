#include "settings.h"
#include "ui/stage_displays.h"

#include <winrt/Windows.Foundation.h>

#include <cstdio>
#include <string>
#include <vector>

namespace {

int g_failures = 0;

void Require(bool ok, const char* message)
{
    if (ok)
        return;
    std::fprintf(stderr, "FAIL: %s\n", message);
    ++g_failures;
}

atrium::DisplayInfo MakeDisplay(HMONITOR mon, const wchar_t* id, RECT bounds, bool primary)
{
    RECT work = bounds;
    work.bottom -= 48;
    return {mon, id, bounds, work, primary};
}

void TestOuterEdgeAndTargets()
{
    auto* m1 = reinterpret_cast<HMONITOR>(static_cast<uintptr_t>(1));
    auto* m2 = reinterpret_cast<HMONITOR>(static_cast<uintptr_t>(2));
    auto* m3 = reinterpret_cast<HMONITOR>(static_cast<uintptr_t>(3));

    const std::vector<atrium::DisplayInfo> single = {MakeDisplay(m1, L"disp-1", RECT{0, 0, 1920, 1080}, true)};
    Require(!atrium::ResolveStageSideForDisplay(single, 0, false, true), "single display follows default left");
    Require(atrium::ResolveStageSideForDisplay(single, 0, true, true), "single display follows default right");

    // Left secondary with negative X + right primary (typical dual-screen topology).
    const std::vector<atrium::DisplayInfo> leftSecRightPri = {
        MakeDisplay(m1, L"pri", RECT{0, 0, 1707, 1067}, true),
        MakeDisplay(m2, L"sec-left", RECT{-1707, 0, 0, 1067}, false),
    };
    const auto allOuter = atrium::ResolveStageDisplayTargets(leftSecRightPri, L"all", L"", false, true);
    Require(allOuter.size() == 2 && allOuter[0].id == L"pri" && allOuter[0].onRight && allOuter[1].id == L"sec-left" && !allOuter[1].onRight,
            "left secondary uses left edge and right primary uses right outer edge");

    const auto allDefault = atrium::ResolveStageDisplayTargets(leftSecRightPri, L"all", L"", false, false);
    Require(allDefault.size() == 2 && !allDefault[0].onRight && !allDefault[1].onRight, "without outerEdge all displays follow global stageOnRight");

    // Left primary + right secondary.
    const std::vector<atrium::DisplayInfo> leftPriRightSec = {
        MakeDisplay(m1, L"pri-left", RECT{0, 0, 1920, 1080}, true),
        MakeDisplay(m2, L"sec-right", RECT{1920, 0, 3840, 1080}, false),
    };
    const auto lrOuter = atrium::ResolveStageDisplayTargets(leftPriRightSec, L"all", L"", true, true);
    Require(lrOuter.size() == 2 && !lrOuter[0].onRight && lrOuter[1].onRight, "left primary uses left edge and right secondary uses right edge");

    // Three displays: left, center, right.
    const std::vector<atrium::DisplayInfo> three = {
        MakeDisplay(m1, L"left", RECT{-1920, 0, 0, 1080}, false),
        MakeDisplay(m2, L"center", RECT{0, 0, 1920, 1080}, true),
        MakeDisplay(m3, L"right", RECT{1920, 0, 3840, 1080}, false),
    };
    const auto threeOuter = atrium::ResolveStageDisplayTargets(three, L"all", L"", true, true);
    Require(threeOuter.size() == 3 && !threeOuter[0].onRight && threeOuter[1].onRight && threeOuter[2].onRight,
            "three-screen outer edges place left on left, right on right, center falls back to stageOnRight");

    // Vertically stacked displays: no horizontal neighbors, fall back to stageOnRight.
    const std::vector<atrium::DisplayInfo> stacked = {
        MakeDisplay(m1, L"bottom", RECT{0, 0, 1920, 1080}, true),
        MakeDisplay(m2, L"top", RECT{0, -1080, 1920, 0}, false),
    };
    const auto stackedOuter = atrium::ResolveStageDisplayTargets(stacked, L"all", L"", false, true);
    Require(stackedOuter.size() == 2 && !stackedOuter[0].onRight && !stackedOuter[1].onRight,
            "stacked displays with no horizontal neighbors fall back to stageOnRight");

    // Desktop-only mode selects desktopDisplay or falls back to primary.
    const auto desktopPicked = atrium::ResolveStageDisplayTargets(leftSecRightPri, L"desktop", L"sec-left", true, true);
    Require(desktopPicked.size() == 1 && desktopPicked[0].id == L"sec-left" && desktopPicked[0].onRight,
            "desktop mode selects requested desktopDisplay and preserves stageOnRight");
    const auto desktopFallback = atrium::ResolveStageDisplayTargets(leftSecRightPri, L"desktop", L"unplugged-id", false, true);
    Require(desktopFallback.size() == 1 && desktopFallback[0].id == L"pri" && !desktopFallback[0].onRight,
            "desktop mode falls back to primary when desktopDisplay is disconnected");
}

void TestStageStateJsonAndDesktopStow()
{
    atrium::StageHostSavedState v1;
    Require(atrium::ParseStageHostStateJson(LR"({"parked":[{"hwnd":1234,"key":"app.exe|4d2"}],"sets":[["app.exe|4d2"]]})", v1), "v1 stage.json parses");
    Require(v1.byDisplay.empty() && v1.legacy.has_value() && v1.legacy->parked.size() == 1 && v1.legacy->parked[0].hwnd == 1234 &&
                v1.legacy->parked[0].key == L"app.exe|4d2" && v1.legacy->sets.size() == 1,
            "v1 stage.json populates legacy fallback");

    std::unordered_map<std::wstring, atrium::StageDisplaySavedState> map;
    map[L"disp-pri"] = {{{1001, L"a.exe|3e9"}}, {{L"a.exe|3e9"}}};
    map[L"disp-sec"] = {{{2002, L"b.exe|7d2"}}, {{L"b.exe|7d2"}}};
    const std::wstring jsonText = atrium::SerializeStageHostStateJson(map);
    atrium::StageHostSavedState v2;
    Require(atrium::ParseStageHostStateJson(jsonText, v2), "v2 multi-monitor stage.json parses");
    Require(!v2.legacy.has_value() && v2.byDisplay.size() == 2 && v2.byDisplay.at(L"disp-pri").parked[0].hwnd == 1001 &&
                v2.byDisplay.at(L"disp-sec").parked[0].key == L"b.exe|7d2",
            "v2 multi-monitor stage.json round-trips per-display state");

    auto* m1 = reinterpret_cast<HMONITOR>(static_cast<uintptr_t>(1));
    auto* m2 = reinterpret_cast<HMONITOR>(static_cast<uintptr_t>(2));
    Require(atrium::IsDesktopStowOnMonitor(m1, m1) && !atrium::IsDesktopStowOnMonitor(m1, m2) && !atrium::IsDesktopStowOnMonitor(nullptr, nullptr),
            "desktop stow predicate isolates by monitor");
}

void TestStageDisplaySettingsRoundTrip()
{
    atrium::Settings s;
    atrium::Settings parsed;
    Require(s.stageDisplayMode == L"desktop" && !s.stageOuterEdge, "stageDisplayMode defaults to desktop and stageOuterEdge defaults to false");
    s.stageDisplayMode = L"all";
    s.stageOuterEdge = true;
    Require(atrium::Settings::FromJson(s.ToJson(), atrium::Settings{}, parsed) && parsed.stageDisplayMode == L"all" && parsed.stageOuterEdge,
            "stageDisplayMode and stageOuterEdge survive round trip");
    Require(atrium::Settings::FromJson(LR"({"stageDisplayMode":"bogus","stageOuterEdge":"bad"})", s, parsed) && parsed.stageDisplayMode == L"desktop" &&
                parsed.stageOuterEdge,
            "invalid stageDisplayMode normalizes to desktop and malformed stageOuterEdge retains previous value");
}

} // namespace

int main()
{
    winrt::init_apartment();
    TestOuterEdgeAndTargets();
    TestStageStateJsonAndDesktopStow();
    TestStageDisplaySettingsRoundTrip();
    if (g_failures > 0)
        return 1;
    std::printf("stage displays: all checks passed\n");
    return 0;
}
