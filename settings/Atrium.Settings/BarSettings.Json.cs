using System.Globalization;
using System.Text.Json.Nodes;

namespace Atrium.Settings;

internal sealed partial class BarSettings
{
    public JsonObject ToJson()
    {
        var o = new JsonObject
        {
            ["version"] = CurrentVersion,
            ["preset"] = Preset,
            ["transparency"] = Transparency,
            ["cornerRadius"] = CornerRadius,
            ["blur"] = Blur,
            ["refraction"] = Refraction,
            ["edge"] = Edge,
            ["dispersion"] = Dispersion,
            ["highlight"] = Highlight,
            ["shadow"] = Shadow,
            ["tint"] = "#" + Tint.ToString("X6", CultureInfo.InvariantCulture),
            ["width"] = Width,
            ["height"] = Height,
            ["margin"] = Margin,
            ["iconSize"] = IconSize,
            ["iconSpacing"] = IconSpacing,
            ["magnify"] = Magnify,
            ["hoverRise"] = HoverRise,
            ["riseNear"] = RiseNear,
            ["magnifyNear"] = MagnifyNear,
            ["nearEnter"] = NearEnter,
            ["nearLeave"] = NearLeave,
            ["showClock"] = ShowClock,
            ["showClockSeconds"] = ShowClockSeconds,
            ["showTray"] = ShowTray,
            ["trayHost"] = TrayHost,
            ["showStart"] = ShowStart,
            ["startTray"] = StartTray,
            ["startStatus"] = StartStatus,
            ["startCentered"] = StartCentered,
            ["startWithBar"] = StartWithBar,
            ["startHideLabels"] = StartHideLabels,
            ["showStatus"] = ShowStatus,
            ["showNotifications"] = ShowNotifications,
            ["showDesktop"] = ShowDesktop,
            ["autoWidth"] = AutoWidth,
            ["showRunning"] = ShowRunning,
            ["showLaunchpad"] = ShowLaunchpad,
            ["launchpadMaterial"] = LaunchpadMaterial,
            ["launchpadLayout"] = LaunchpadLayout,
            ["launchpadHideLabels"] = LaunchpadHideLabels,
            ["showNowPlaying"] = ShowNowPlaying,
            ["nowPlayingShowPaused"] = NowPlayingShowPaused,
            ["nowPlayingMotion"] = NowPlayingMotion,
            ["nowPlayingRhythm"] = NowPlayingRhythm,
            ["nowPlayingAppMode"] = NowPlayingAppMode,
            ["showFolderStacks"] = ShowFolderStacks,
            ["folderStackLayout"] = FolderStackLayout,
            ["folderStackMax"] = (double)FolderStackMax, // as the other numbers: read back as a double in memory too
            ["textColor"] = TextColor,
            ["language"] = Language,
            ["autoHide"] = AutoHide,
            ["barDodge"] = BarDodge,
            ["barReserve"] = BarReserve,
            ["barFullscreenHide"] = BarFullscreenHide,
            ["barEdge"] = BarEdge,
            ["statusStyle"] = StatusStyle,
            ["menuBar"] = MenuBar,
            ["menuBarStyle"] = MenuBarStyle,
            ["dockDisplayMode"] = DockDisplayMode,
            ["dockDisplayDelay"] = DockDisplayDelay,
            ["dockDisplay"] = DockDisplay,
            ["desktopDisplay"] = DesktopDisplay,
            ["taskbarApps"] = TaskbarApps,
            ["taskbarRightPrimaryOnly"] = TaskbarRightPrimaryOnly,
            ["windowsContextMenu"] = WindowsContextMenu,
            ["clickWindowPicker"] = ClickWindowPicker,
            ["notifyTimeout"] = NotifyTimeout,
            ["notifyAlways"] = NotifyAlways,
            ["notifyPlacement"] = NotifyPlacement,
            ["notifyHideBody"] = NotifyHideBody,
            ["notifyFullscreen"] = NotifyFullscreen,
            ["imeStatus"] = ImeStatus,
            ["imeBubble"] = ImeBubble,
            ["notifyListener"] = NotifyListener,
            ["notifyWeChat"] = NotifyWeChat,
            ["wechatBlockOfficial"] = WeChatBlockOfficial,
            ["wechatReadDb"] = WeChatReadDb,
            ["notifyFeishu"] = NotifyFeishu,
            ["notifyQQ"] = NotifyQQ,
            ["notifyWeCom"] = NotifyWeCom,
            ["notifyDingTalk"] = NotifyDingTalk,
            ["attentionLight"] = AttentionLight,
            ["attentionBounce"] = AttentionBounce,
            ["barBadges"] = BarBadges,
            ["bar"] = Bar,
            ["widgets"] = Widgets,
            ["widgetsOnRight"] = WidgetsOnRight,
            ["widgetBackdrop"] = WidgetBackdrop,
            ["stageManager"] = StageManager,
            ["stageDisplayMode"] = StageDisplayMode,
            ["stageOnRight"] = StageOnRight,
            ["stageOuterEdge"] = StageOuterEdge,
            ["stageAutoHide"] = StageAutoHide,
            ["stageMinimize"] = StageMinimize,
            ["stageDragMerge"] = StageDragMerge,
            ["stageAvoid"] = StageAvoid,
            ["stageCloseButton"] = StageCloseButton,
            ["stageScrollWrap"] = StageScrollWrap,
            ["stageNotFullscreen"] = StageNotFullscreen,
            ["widgetMaterial"] = WidgetMaterial,
            ["hideTaskbar"] = HideTaskbar,
            ["hideTaskbarKeepWindow"] = HideTaskbarKeepWindow,
            ["genieMinimize"] = GenieMinimize,
            ["genieSpeed"] = GenieSpeed,
            ["windowPeek"] = WindowPeek,
            ["hideBanners"] = HideBanners,
            ["remoteVisible"] = RemoteVisible,
            ["winKeyStart"] = WinKeyStart,
            ["winNumbers"] = WinNumbers,
            ["startOnLogin"] = StartOnLogin,
            ["startupMode"] = StartupMode,
            ["autoUpdate"] = AutoUpdate,
        };
        static JsonArray ToStringArray(List<string> list)
        {
            var array = new JsonArray();
            foreach (string item in list)
                array.Add(item);
            return array;
        }
        o["stageExcluded"] = ToStringArray(StageExcluded);
        o["nowPlayingApps"] = ToStringArray(NowPlayingApps);
        o["folderStacks"] = ToStringArray(FolderStacks);
        o["folderStackFiles"] = ToStringArray(FolderStackFiles);
        o["controlModules"] = ToStringArray(ControlModules);
        o["menuBarItems"] = ToStringArray(MenuBarItems);
        if (StartSize.Length > 0)
            o["startSize"] = StartSize;
        if (StartIcon.Length > 0)
            o["startIcon"] = StartIcon;
        if (Pins != null) o["pins"] = PinsJson(Pins);
        o["menuBarApps"] = PinsJson(MenuBarApps);
        return o;
    }

    private static JsonArray PinsJson(IEnumerable<PinnedApp> pins)
    {
        var a = new JsonArray();
        foreach (var p in pins)
        {
            var pin = new JsonObject { ["name"] = p.Name, ["path"] = p.Path, ["args"] = p.Args, ["aumid"] = p.Aumid };
            if (p.MultipleWindows is bool multiple) pin["multipleWindows"] = multiple;
            a.Add(pin);
        }
        return a;
    }

    // Pins as settings.json keeps them (pins, menuBarApps): entries without a path or an AUMID dropped.
    private static List<PinnedApp> ReadPins(JsonArray arr)
    {
        var pins = new List<PinnedApp>();
        foreach (var node in arr)
        {
            if (node is not JsonObject e) continue;
            string PinStr(string k) => e[k] is JsonValue v && v.TryGetValue(out string? x) && x != null ? x : "";
            bool? multiple = e["multipleWindows"] is JsonValue flag && flag.TryGetValue(out bool value) ? value : null;
            var pin = new PinnedApp(PinStr("name"), PinStr("path"), PinStr("args"), PinStr("aumid"), multiple);
            if (pin.Path.Length > 0 || pin.Aumid.Length > 0) pins.Add(pin);
        }
        return pins;
    }

    // Missing or malformed keys keep the values of `fallback`.
    public static BarSettings FromJson(JsonObject? o, BarSettings fallback)
    {
        var s = new BarSettings();
        var f = fallback;
        double Num(string k, double d) => o?[k] is JsonValue v && v.TryGetValue(out double x) && double.IsFinite(x) ? x : d;
        string Str(string key, string value) => o?[key] is JsonValue v && v.TryGetValue(out string? text) && text != null ? text : value;
        string preset = Str("preset", f.Preset);
        s.Preset = preset is "liquid" or "frosted" ? preset : "custom";
        s.Transparency = Math.Clamp(Num("transparency", f.Transparency), 0, 1);
        s.CornerRadius = Math.Clamp(Num("cornerRadius", f.CornerRadius), 0, 200);
        s.Blur = Math.Clamp(Num("blur", f.Blur), 0, 1);
        s.Refraction = Math.Clamp(Num("refraction", f.Refraction), 0, 60);
        s.Edge = Math.Clamp(Num("edge", f.Edge), 1, 80);
        s.Dispersion = Math.Clamp(Num("dispersion", f.Dispersion), 0, 0.5);
        s.Highlight = Math.Clamp(Num("highlight", f.Highlight), 0, 1);
        s.Shadow = Math.Clamp(Num("shadow", f.Shadow), 0, 1);
        s.Width = Math.Clamp(Num("width", f.Width), 200, 4000);
        s.Height = Math.Clamp(Num("height", f.Height), 32, 160);
        s.Margin = Math.Clamp(Num("margin", f.Margin), 0, 400);
        s.IconSize = Math.Clamp(Num("iconSize", f.IconSize), 16, 64);
        s.IconSpacing = Math.Clamp(Num("iconSpacing", f.IconSpacing), 2, 40);
        s.Magnify = Math.Clamp(Num("magnify", f.Magnify), 1, 2);
        s.Tint = f.Tint & 0xFFFFFFu;
        if (o?["tint"] is JsonValue t && t.TryGetValue(out string? ts) && ts is { Length: 7 } && ts[0] == '#' &&
            ts.Skip(1).All(char.IsAsciiHexDigit) &&
            uint.TryParse(ts.AsSpan(1), NumberStyles.HexNumber, CultureInfo.InvariantCulture, out uint tint))
        {
            s.Tint = tint & 0xFFFFFFu;
        }

        bool Flag(string k, bool d) => o?[k] is JsonValue v && v.TryGetValue(out bool b) ? b : d;
        s.HoverRise = Flag("hoverRise", f.HoverRise);
        s.RiseNear = Flag("riseNear", f.RiseNear);
        s.MagnifyNear = Flag("magnifyNear", f.MagnifyNear);
        s.NearEnter = Math.Clamp(Num("nearEnter", f.NearEnter), 2, 160);
        s.NearLeave = Math.Clamp(Num("nearLeave", f.NearLeave), 2, 200);
        s.ShowClock = Flag("showClock", f.ShowClock);
        s.ShowClockSeconds = Flag("showClockSeconds", f.ShowClockSeconds);
        s.ShowTray = Flag("showTray", f.ShowTray);
        s.TrayHost = Flag("trayHost", f.TrayHost);
        s.ShowStart = Flag("showStart", f.ShowStart);
        s.StartTray = Flag("startTray", f.StartTray);
        s.StartStatus = Flag("startStatus", f.StartStatus);
        s.StartCentered = Flag("startCentered", f.StartCentered);
        s.StartWithBar = Flag("startWithBar", f.StartWithBar);
        s.StartHideLabels = Flag("startHideLabels", f.StartHideLabels);
        string startSize = Str("startSize", f.StartSize);
        s.StartSize = startSize is "small" or "medium" or "large" or "xlarge" ? startSize : "";
        string startIcon = Str("startIcon", f.StartIcon);
        s.StartIcon = startIcon is "small" or "medium" or "large" or "xlarge" ? startIcon : "";
        s.ShowStatus = Flag("showStatus", f.ShowStatus);
        s.ShowNotifications = Flag("showNotifications", f.ShowNotifications);
        s.ShowDesktop = Flag("showDesktop", f.ShowDesktop);
        s.AutoWidth = Flag("autoWidth", f.AutoWidth);
        s.ShowRunning = Flag("showRunning", f.ShowRunning);
        s.NotifyTimeout = Math.Clamp(Num("notifyTimeout", f.NotifyTimeout), 3, 30);
        s.NotifyAlways = Flag("notifyAlways", f.NotifyAlways);
        s.NotifyHideBody = Flag("notifyHideBody", f.NotifyHideBody);
        s.NotifyFullscreen = Flag("notifyFullscreen", f.NotifyFullscreen);
        s.ImeStatus = Flag("imeStatus", f.ImeStatus);
        s.ImeBubble = Flag("imeBubble", f.ImeBubble);
        // Version 1 files saved the old default (off): from version 2 it is on (as in the core).
        bool v1 = o?["version"] is JsonValue ver && ver.TryGetValue(out double vn) && vn < 2;
        s.NotifyListener = v1 ? f.NotifyListener : Flag("notifyListener", f.NotifyListener);
        s.NotifyWeChat = Flag("notifyWeChat", f.NotifyWeChat);
        s.WeChatBlockOfficial = Flag("wechatBlockOfficial", f.WeChatBlockOfficial);
        s.WeChatReadDb = Flag("wechatReadDb", f.WeChatReadDb);
        s.NotifyFeishu = Flag("notifyFeishu", f.NotifyFeishu);
        s.NotifyQQ = Flag("notifyQQ", f.NotifyQQ);
        s.NotifyWeCom = Flag("notifyWeCom", f.NotifyWeCom);
        s.NotifyDingTalk = Flag("notifyDingTalk", f.NotifyDingTalk);
        s.AttentionLight = Flag("attentionLight", f.AttentionLight);
        s.AttentionBounce = Flag("attentionBounce", f.AttentionBounce);
        s.BarBadges = Flag("barBadges", f.BarBadges);
        s.Bar = Flag("bar", f.Bar);
        s.Widgets = Flag("widgets", f.Widgets);
        s.WidgetsOnRight = Flag("widgetsOnRight", f.WidgetsOnRight);
        string widgetBackdrop = Str("widgetBackdrop", f.WidgetBackdrop);
        s.WidgetBackdrop = widgetBackdrop == "wallpaper" ? "wallpaper" : "desktop";
        s.StageManager = Flag("stageManager", f.StageManager);
        string stageDisplayMode = Str("stageDisplayMode", f.StageDisplayMode);
        s.StageDisplayMode = stageDisplayMode == "desktop" ? "desktop" : "all";
        s.StageOnRight = Flag("stageOnRight", f.StageOnRight);
        s.StageOuterEdge = Flag("stageOuterEdge", f.StageOuterEdge);
        s.StageAutoHide = Flag("stageAutoHide", f.StageAutoHide);
        s.StageMinimize = Flag("stageMinimize", f.StageMinimize);
        s.StageDragMerge = Flag("stageDragMerge", f.StageDragMerge);
        s.StageAvoid = Flag("stageAvoid", f.StageAvoid);
        s.StageCloseButton = Flag("stageCloseButton", f.StageCloseButton);
        s.StageScrollWrap = Flag("stageScrollWrap", f.StageScrollWrap);
        s.StageNotFullscreen = Flag("stageNotFullscreen", f.StageNotFullscreen);
        s.StageExcluded = ReadStringArray(o, "stageExcluded", f.StageExcluded);
        ReadExtrasJson(o, s, f);
        string widgetMaterial = Str("widgetMaterial", f.WidgetMaterial);
        s.WidgetMaterial = widgetMaterial is "dusk" or "color" ? widgetMaterial : "glass";
        s.HideTaskbar = Flag("hideTaskbar", f.HideTaskbar);
        s.HideTaskbarKeepWindow = Flag("hideTaskbarKeepWindow", f.HideTaskbarKeepWindow);
        s.GenieMinimize = Flag("genieMinimize", f.GenieMinimize);
        s.GenieSpeed = NormalizeGenieSpeed(Str("genieSpeed", f.GenieSpeed));
        s.WindowPeek = Flag("windowPeek", f.WindowPeek);
        s.HideBanners = Flag("hideBanners", f.HideBanners);
        s.RemoteVisible = Flag("remoteVisible", f.RemoteVisible);
        s.WinKeyStart = Flag("winKeyStart", f.WinKeyStart);
        s.WinNumbers = Flag("winNumbers", f.WinNumbers);
        s.StartOnLogin = Flag("startOnLogin", f.StartOnLogin);
        s.StartupMode = Str("startupMode", f.StartupMode) == "task" ? "task" : "run";
        s.AutoUpdate = Flag("autoUpdate", f.AutoUpdate);
        string mode = Str("dockDisplayMode", f.DockDisplayMode);
        s.DockDisplayMode = mode is "primary" or "fixed" or "all" ? mode : "follow";
        s.DockDisplayDelay = Math.Clamp(Num("dockDisplayDelay", f.DockDisplayDelay), 100, 2000);
        s.DockDisplay = Str("dockDisplay", f.DockDisplay);
        s.DesktopDisplay = Str("desktopDisplay", f.DesktopDisplay);
        string apps = Str("taskbarApps", f.TaskbarApps);
        s.TaskbarApps = apps is "primaryAndWindow" or "window" ? apps : "all";
        s.TaskbarRightPrimaryOnly = Flag("taskbarRightPrimaryOnly", f.TaskbarRightPrimaryOnly);
        s.WindowsContextMenu = Flag("windowsContextMenu", f.WindowsContextMenu);
        s.ClickWindowPicker = Flag("clickWindowPicker", f.ClickWindowPicker);
        string placement = Str("notifyPlacement", f.NotifyPlacement);
        s.NotifyPlacement = NotifyCorners.Contains(placement) ? placement : "dock";
        string textColor = Str("textColor", f.TextColor);
        s.TextColor = textColor is "light" or "dark" ? textColor : "auto";
        string autoHide = Str("autoHide", f.AutoHide);
        s.AutoHide = autoHide is "never" or "always" ? autoHide : "fullscreen";
        s.BarDodge = Flag("barDodge", autoHide == "dodge" && o?["barDodge"] == null || f.BarDodge);
        s.BarReserve = Flag("barReserve", f.BarReserve);
        s.BarFullscreenHide = Flag("barFullscreenHide", f.BarFullscreenHide);
        string barEdge = Str("barEdge", f.BarEdge);
        s.BarEdge = barEdge is "top" or "left" or "right" ? barEdge : "bottom";
        string language = Str("language", f.Language);
        s.Language = !LocalizationValidation.ValidTag(language) ? "auto" : language == "zh" ? "zh-Hans" : language;
        string statusStyle = Str("statusStyle", f.StatusStyle);
        s.StatusStyle = statusStyle == "icons" ? "icons" : "ring";
        s.MenuBar = Flag("menuBar", f.MenuBar);
        string menuBarStyle = Str("menuBarStyle", f.MenuBarStyle);
        s.MenuBarStyle = menuBarStyle is "dark" or "transparent" ? menuBarStyle : "light";
        var menuBarItems = ReadStringArray(o, "menuBarItems", f.MenuBarItems);
        s.MenuBarItems = [.. MenuBarItemIds.Where(menuBarItems.Contains)];
        // Known modules only, each once, in the order given; the night light module that was is dark mode now.
        s.ControlModules = [.. ReadStringArray(o, "controlModules", f.ControlModules).Select(id => id == "nightlight" ? "darkmode" : id)
            .Where(ControlModuleIds.Contains).Distinct()];
        s.Pins = f.Pins == null ? null : [.. f.Pins];
        if (o?["pins"] is JsonArray arr) s.Pins = ReadPins(arr);
        if (s.Pins is { Count: > 64 }) s.Pins.RemoveRange(64, s.Pins.Count - 64);
        s.MenuBarApps = o?["menuBarApps"] is JsonArray menuApps ? ReadPins(menuApps) : [.. f.MenuBarApps];
        if (s.MenuBarApps.Count > MaxMenuBarApps) s.MenuBarApps.RemoveRange(MaxMenuBarApps, s.MenuBarApps.Count - MaxMenuBarApps);
        s.Clamp();
        return s;
    }

    private static List<string> ReadStringArray(JsonObject? o, string key, List<string>? fallback, int maxCount = int.MaxValue)
    {
        const string AsciiWs = " \t\r\n\v\f";
        var result = new List<string>();
        void AddTrimmed(string? raw)
        {
            if (raw == null || result.Count >= maxCount) return;
            string trimmed = raw.AsSpan().Trim(AsciiWs).ToString();
            if (trimmed.Length > 0) result.Add(trimmed);
        }
        if (o?[key] is JsonArray array)
        {
            foreach (var node in array)
            {
                if (node is JsonValue value && value.TryGetValue(out string? item))
                    AddTrimmed(item);
            }
        }
        else if (fallback != null)
        {
            foreach (string item in fallback)
                AddTrimmed(item);
        }
        return result;
    }

    private static bool IsFolderRootSlash(ReadOnlySpan<char> path)
    {
        if (path.Length == 1) return path[0] is '\\' or '/';
        if (path.Length == 2) return path[0] == '\\' && path[1] == '\\';
        if (path.Length == 3) return char.IsAsciiLetter(path[0]) && path[1] == ':' && path[2] is '\\' or '/';
        if (path.Length == 7 && (path.StartsWith(@"\\?\") || path.StartsWith(@"\\.\")))
            return char.IsAsciiLetter(path[4]) && path[5] == ':' && path[6] is '\\' or '/';
        return false;
    }

    private static List<string> ReadUniquePaths(JsonObject? o, string key, List<string>? fallback, bool trimTrailingSlashes, int maxCount = 32)
    {
        var raw = ReadStringArray(o, key, fallback);
        var result = new List<string>(Math.Min(raw.Count, maxCount));
        var seen = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (string item in raw)
        {
            var span = item.AsSpan();
            if (trimTrailingSlashes)
            {
                while (span.Length > 0 && span[^1] is '\\' or '/' && !IsFolderRootSlash(span))
                    span = span[..^1];
                if (span.Length == 0) continue;
            }
            string norm = span.ToString();
            string dedupeKey = norm.Replace('/', '\\');
            if (seen.Add(dedupeKey))
            {
                result.Add(norm);
                if (result.Count >= maxCount) break;
            }
        }
        return result;
    }

    private static void ReadExtrasJson(JsonObject? o, BarSettings s, BarSettings f)
    {
        bool Flag(string k, bool d) => o?[k] is JsonValue v && v.TryGetValue(out bool b) ? b : d;
        string Str(string k, string d) => o?[k] is JsonValue v && v.TryGetValue(out string? t) && t != null ? t : d;
        s.ShowLaunchpad = Flag("showLaunchpad", f.ShowLaunchpad);
        s.LaunchpadMaterial = Str("launchpadMaterial", f.LaunchpadMaterial) == "tint" ? "tint" : "bar";
        s.LaunchpadLayout = Str("launchpadLayout", f.LaunchpadLayout) == "fullscreen" ? "fullscreen" : "window";
        s.LaunchpadHideLabels = Flag("launchpadHideLabels", f.LaunchpadHideLabels);
        s.ShowNowPlaying = Flag("showNowPlaying", f.ShowNowPlaying);
        s.NowPlayingShowPaused = Flag("nowPlayingShowPaused", f.NowPlayingShowPaused);
        string motion = Str("nowPlayingMotion", f.NowPlayingMotion);
        s.NowPlayingMotion = motion is "off" or "subtle" or "vivid" ? motion : "normal";
        s.NowPlayingRhythm = Str("nowPlayingRhythm", f.NowPlayingRhythm) == "loop" ? "loop" : "live";
        string appMode = Str("nowPlayingAppMode", f.NowPlayingAppMode);
        s.NowPlayingAppMode = appMode is "allow" or "block" ? appMode : "all";
        s.NowPlayingApps = ReadStringArray(o, "nowPlayingApps", f.NowPlayingApps, 64);
        s.ShowFolderStacks = Flag("showFolderStacks", f.ShowFolderStacks);
        string stackLayout = Str("folderStackLayout", f.FolderStackLayout);
        s.FolderStackLayout = stackLayout == "column" ? "column" : "fan";
        double rawMax = o?["folderStackMax"] is JsonValue mv && mv.TryGetValue(out double mx) && double.IsFinite(mx) ? mx : f.FolderStackMax;
        s.FolderStackMax = (int)Math.Round(Math.Clamp(rawMax, 4, 24), MidpointRounding.AwayFromZero);
        s.FolderStacks = ReadUniquePaths(o, "folderStacks", f.FolderStacks, trimTrailingSlashes: true, 32);
        s.FolderStackFiles = ReadUniquePaths(o, "folderStackFiles", f.FolderStackFiles, trimTrailingSlashes: false, 32);
    }
}
