// ============================================================================
//  TrueHeight v1.0.0  -  Automatic SteamVR floor-height lock
//
//  Steam-ready build: system-tray app with a settings window.
//  Control loop: continuously offsets the vertical origin of the SteamVR
//  standing tracking universe (chaperone) so the HMD always sits at a fixed
//  height above the play-area floor.
//
//  CLI:  TrueHeight.exe               normal start (tray)
//        TrueHeight.exe --register    auto-start with SteamVR
//        TrueHeight.exe --unregister  remove auto-start
//
//  Global hotkeys: F7 reload config | F8 pause/resume | F9 restore real floor
//
//  License: MIT (this file). Ships with openvr_api.dll (BSD-3, Valve).
// ============================================================================

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <commctrl.h>
#include <shlobj.h>
#include <mmsystem.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string>
#include <fstream>
#include <algorithm>
#include <chrono>

#include "openvr.h"
#include "../res/resource.h"

// ---------------------------------------------------------------------------
// Constants / IDs
// ---------------------------------------------------------------------------
static const char* kAppName    = "TrueHeight";
static const char* kAppVersion = "1.1.0";
static const char* kAppKey     = "pol.trueheight";   // rename before Steam release
static const char* kWndClass   = "TrueHeightWnd";

#define WMAPP_TRAY   (WM_APP + 1)
#define WMAPP_SHOW   (WM_APP + 2)

enum {
    IDC_STATUS1 = 1001, IDC_STATUS2,
    IDC_CHK_ENABLED = 1010, IDC_LBL_HEIGHT, IDC_EDIT_HEIGHT, IDC_TRACK,
    IDC_LBL_SMOOTH, IDC_EDIT_SMOOTH,
    IDC_LBL_DEAD,   IDC_EDIT_DEAD,
    IDC_LBL_SPEED,  IDC_EDIT_SPEED,
    IDC_CHK_WORN, IDC_CHK_INVERT, IDC_CHK_RESTORE, IDC_CHK_AUTOSTART, IDC_CHK_NECK,
    IDC_BTN_APPLY = 1030, IDC_BTN_RESTORE, IDC_HINT,
    IDM_TRAY_SHOW = 2001, IDM_TRAY_TOGGLE, IDM_TRAY_RESTORE, IDM_TRAY_QUIT
};

// ---------------------------------------------------------------------------
// Config
// ---------------------------------------------------------------------------
struct Config
{
    float target_height_cm  = 190.0f;
    float smoothing_time_ms = 300.0f;
    float deadzone_cm       = 1.5f;
    float max_speed_m_s     = 1.0f;
    float update_hz         = 60.0f;
    float max_offset_m      = 3.0f;
    bool  only_when_worn    = true;
    bool  start_enabled     = true;
    bool  restore_on_exit   = true;
    bool  invert            = false;
};

// ---------------------------------------------------------------------------
// Shared state (GUI thread <-> VR worker thread)
// ---------------------------------------------------------------------------
static CRITICAL_SECTION g_cfgLock;
static Config           g_cfg;                    // guarded by g_cfgLock

static volatile LONG  g_stop        = 0;
static volatile LONG  g_enabled     = 1;
static volatile LONG  g_connected   = 0;
static volatile LONG  g_reqRestore  = 0;          // worker: restore real floor
static volatile LONG  g_reqReload   = 0;          // worker: reload config file
static volatile LONG  g_stateCode   = 0;          // index into kStates
static volatile LONG  g_autoLaunch  = -1;         // -1 unknown, 0 off, 1 on
static volatile float g_heightCm    = 0.0f;
static volatile float g_offsetCm    = 0.0f;

static const char* kStates[] = {
    "WAITING FOR STEAMVR", "PAUSED", "LOCKED", "HEADSET OFF", "NO TRACKING"
};
enum { ST_WAITING = 0, ST_PAUSED, ST_LOCKED, ST_HMDOFF, ST_NOTRACK };

static HWND g_hwnd = nullptr;

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------
static std::string ExeDir()
{
    char buf[MAX_PATH];
    GetModuleFileNameA(nullptr, buf, MAX_PATH);
    std::string s(buf);
    size_t p = s.find_last_of("\\/");
    return (p == std::string::npos) ? std::string(".") : s.substr(0, p);
}

static std::string ConfigPath()
{
    char appdata[MAX_PATH];
    if (SUCCEEDED(SHGetFolderPathA(nullptr, CSIDL_APPDATA, nullptr, 0, appdata)))
    {
        std::string dir = std::string(appdata) + "\\TrueHeight";
        CreateDirectoryA(dir.c_str(), nullptr);
        return dir + "\\config.ini";
    }
    return ExeDir() + "\\config.ini";  // fallback
}

static std::string Trim(const std::string& in)
{
    size_t a = in.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = in.find_last_not_of(" \t\r\n");
    return in.substr(a, b - a + 1);
}

static float ParseFloat(std::string v, float fallback)
{
    std::replace(v.begin(), v.end(), ',', '.');   // ES locale friendliness
    char* end = nullptr;
    float f = strtof(v.c_str(), &end);
    return (end && end != v.c_str()) ? f : fallback;
}

static bool ParseBool(const std::string& v, bool fallback)
{
    std::string s = v;
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    if (s == "true"  || s == "1" || s == "yes" || s == "on")  return true;
    if (s == "false" || s == "0" || s == "no"  || s == "off") return false;
    return fallback;
}

static float Clampf(float v, float lo, float hi)
{
    return std::max(lo, std::min(hi, v));
}

static void SanitizeConfig(Config& c)
{
    c.target_height_cm  = Clampf(c.target_height_cm, 100.0f, 230.0f);
    c.smoothing_time_ms = Clampf(c.smoothing_time_ms, 50.0f, 5000.0f);
    c.deadzone_cm       = Clampf(c.deadzone_cm, 0.0f, 10.0f);
    c.max_speed_m_s     = Clampf(c.max_speed_m_s, 0.1f, 5.0f);
    c.update_hz         = Clampf(c.update_hz, 10.0f, 144.0f);
    c.max_offset_m      = Clampf(c.max_offset_m, 0.5f, 5.0f);
}

static void SaveConfig(const Config& c)
{
    std::ofstream f(ConfigPath());
    f << "; TrueHeight " << kAppVersion << " config (auto-generated)\n"
      << "target_height_cm="  << c.target_height_cm  << "\n"
      << "smoothing_time_ms=" << c.smoothing_time_ms << "\n"
      << "deadzone_cm="       << c.deadzone_cm       << "\n"
      << "max_speed_m_s="     << c.max_speed_m_s     << "\n"
      << "update_hz="         << c.update_hz         << "\n"
      << "max_offset_m="      << c.max_offset_m      << "\n"
      << "only_when_worn="    << (c.only_when_worn  ? "true" : "false") << "\n"
      << "start_enabled="     << (c.start_enabled   ? "true" : "false") << "\n"
      << "restore_on_exit="   << (c.restore_on_exit ? "true" : "false") << "\n"
      << "invert="            << (c.invert          ? "true" : "false") << "\n";
}

static void LoadConfig(Config& cfg)
{
    std::ifstream f(ConfigPath());
    if (!f.good()) { SaveConfig(cfg); return; }
    std::string line;
    while (std::getline(f, line))
    {
        size_t c = line.find_first_of(";#");
        if (c != std::string::npos) line = line.substr(0, c);
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = Trim(line.substr(0, eq));
        std::string val = Trim(line.substr(eq + 1));
        if (key.empty() || val.empty()) continue;

        if      (key == "target_height_cm")  cfg.target_height_cm  = ParseFloat(val, cfg.target_height_cm);
        else if (key == "smoothing_time_ms") cfg.smoothing_time_ms = ParseFloat(val, cfg.smoothing_time_ms);
        else if (key == "deadzone_cm")       cfg.deadzone_cm       = ParseFloat(val, cfg.deadzone_cm);
        else if (key == "max_speed_m_s")     cfg.max_speed_m_s     = ParseFloat(val, cfg.max_speed_m_s);
        else if (key == "update_hz")         cfg.update_hz         = ParseFloat(val, cfg.update_hz);
        else if (key == "max_offset_m")      cfg.max_offset_m      = ParseFloat(val, cfg.max_offset_m);
        else if (key == "only_when_worn")    cfg.only_when_worn    = ParseBool(val, cfg.only_when_worn);
        else if (key == "start_enabled")     cfg.start_enabled     = ParseBool(val, cfg.start_enabled);
        else if (key == "restore_on_exit")   cfg.restore_on_exit   = ParseBool(val, cfg.restore_on_exit);
        else if (key == "invert")            cfg.invert            = ParseBool(val, cfg.invert);
    }
    SanitizeConfig(cfg);
}

// ---------------------------------------------------------------------------
// Chaperone manipulation (worker thread only)
// ---------------------------------------------------------------------------
static bool ApplyFloorDelta(float matDeltaY)
{
    vr::IVRChaperoneSetup* cs = vr::VRChaperoneSetup();
    if (!cs) return false;
    cs->RevertWorkingCopy();
    vr::HmdMatrix34_t m;
    if (!cs->GetWorkingStandingZeroPoseToRawTrackingPose(&m)) return false;
    m.m[1][3] += matDeltaY;
    cs->SetWorkingStandingZeroPoseToRawTrackingPose(&m);
    return cs->CommitWorkingCopy(vr::EChaperoneConfigFile_Live);
}

static void RestoreFloor()
{
    vr::IVRChaperoneSetup* cs = vr::VRChaperoneSetup();
    if (!cs) return;
    cs->ReloadFromDisk(vr::EChaperoneConfigFile_Live);
    cs->CommitWorkingCopy(vr::EChaperoneConfigFile_Live);
}

// ---------------------------------------------------------------------------
// SteamVR auto-start registration
// ---------------------------------------------------------------------------
static bool SetAutostart(bool on, std::string& err)
{
    if (!g_connected || !vr::VRApplications()) { err = "SteamVR is not running."; return false; }
    std::string manifest = ExeDir() + "\\trueheight.vrmanifest";
    DWORD attrs = GetFileAttributesA(manifest.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES)
    { err = "trueheight.vrmanifest not found next to TrueHeight.exe."; return false; }

    if (on)
    {
        vr::EVRApplicationError ae = vr::VRApplications()->AddApplicationManifest(manifest.c_str());
        if (ae != vr::VRApplicationError_None && ae != vr::VRApplicationError_AppKeyAlreadyExists)
        { char b[64]; sprintf(b, "AddApplicationManifest error %d", (int)ae); err = b; return false; }
        vr::VRApplications()->SetApplicationAutoLaunch(kAppKey, true);
    }
    else
    {
        vr::VRApplications()->SetApplicationAutoLaunch(kAppKey, false);
    }
    return true;
}

// ---------------------------------------------------------------------------
// VR worker thread: connect / control loop / reconnect
// ---------------------------------------------------------------------------
static DWORD WINAPI VrWorker(LPVOID)
{
    using SClock = std::chrono::steady_clock;

    bool  restoreOnExit = true;
    float appliedOffset = 0.0f;
    bool  pF7 = false, pF8 = false, pF9 = false;
    auto  tPrev = SClock::now();

    while (!g_stop)
    {
        // ---- (Re)connect to SteamVR without force-launching it -------------
        if (!g_connected)
        {
            InterlockedExchange(&g_stateCode, ST_WAITING);
            vr::EVRInitError ierr = vr::VRInitError_None;
            vr::VR_Init(&ierr, vr::VRApplication_Background);
            if (ierr != vr::VRInitError_None)
            {
                for (int i = 0; i < 20 && !g_stop; ++i) Sleep(100);
                continue;
            }
            InterlockedExchange(&g_connected, 1);
            appliedOffset = 0.0f;
            InterlockedExchange(&g_autoLaunch,
                (vr::VRApplications() &&
                 vr::VRApplications()->GetApplicationAutoLaunch(kAppKey)) ? 1 : 0);
            tPrev = SClock::now();
        }

        // ---- SteamVR events -------------------------------------------------
        bool steamvrQuit = false;
        vr::VREvent_t ev;
        while (vr::VRSystem() && vr::VRSystem()->PollNextEvent(&ev, sizeof(ev)))
        {
            if (ev.eventType == vr::VREvent_Quit)
            {
                vr::VRSystem()->AcknowledgeQuit_Exiting();
                steamvrQuit = true;
            }
        }
        if (steamvrQuit)
        {
            vr::VR_Shutdown();
            InterlockedExchange(&g_connected, 0);
            InterlockedExchange(&g_autoLaunch, -1);
            g_offsetCm = 0.0f;
            Sleep(2000);
            continue;
        }

        // ---- Copy config ----------------------------------------------------
        Config cfg;
        EnterCriticalSection(&g_cfgLock);
        cfg = g_cfg;
        LeaveCriticalSection(&g_cfgLock);
        restoreOnExit = cfg.restore_on_exit;

        // ---- Global hotkeys -------------------------------------------------
        bool f7 = (GetAsyncKeyState(VK_F7) & 0x8000) != 0;
        bool f8 = (GetAsyncKeyState(VK_F8) & 0x8000) != 0;
        bool f9 = (GetAsyncKeyState(VK_F9) & 0x8000) != 0;
        if (f7 && !pF7) InterlockedExchange(&g_reqReload, 1);
        if (f8 && !pF8) InterlockedExchange(&g_enabled, g_enabled ? 0 : 1);
        if (f9 && !pF9) InterlockedExchange(&g_reqRestore, 1);
        pF7 = f7; pF8 = f8; pF9 = f9;

        // ---- Requested actions ----------------------------------------------
        if (InterlockedExchange(&g_reqReload, 0))
        {
            Config fresh; LoadConfig(fresh);
            EnterCriticalSection(&g_cfgLock);
            g_cfg = fresh;
            LeaveCriticalSection(&g_cfgLock);
            cfg = fresh;
        }
        if (InterlockedExchange(&g_reqRestore, 0))
        {
            RestoreFloor();
            appliedOffset = 0.0f;
        }

        // ---- Timing ---------------------------------------------------------
        auto  tNow = SClock::now();
        float dt   = std::chrono::duration<float>(tNow - tPrev).count();
        tPrev = tNow;
        dt = std::min(dt, 0.1f);

        // ---- Control loop ---------------------------------------------------
        LONG state = g_enabled ? ST_LOCKED : ST_PAUSED;

        if (g_enabled && vr::VRSystem())
        {
            vr::TrackedDevicePose_t poses[vr::k_unMaxTrackedDeviceCount];
            vr::VRSystem()->GetDeviceToAbsoluteTrackingPose(
                vr::TrackingUniverseStanding, 0.0f, poses, vr::k_unMaxTrackedDeviceCount);
            const vr::TrackedDevicePose_t& hmd = poses[vr::k_unTrackedDeviceIndex_Hmd];

            bool worn = true;
            if (cfg.only_when_worn)
            {
                worn = vr::VRSystem()->GetTrackedDeviceActivityLevel(vr::k_unTrackedDeviceIndex_Hmd)
                       == vr::k_EDeviceActivityLevel_UserInteraction;
            }

            if (!worn)
            {
                state = ST_HMDOFF;
            }
            else if (!hmd.bPoseIsValid || hmd.eTrackingResult != vr::TrackingResult_Running_OK)
            {
                state = ST_NOTRACK;
            }
            else
            {
                float heightM = hmd.mDeviceToAbsoluteTracking.m[1][3];
                g_heightCm = heightM * 100.0f;

                float err = cfg.target_height_cm * 0.01f - heightM;
                if (std::fabs(err) > cfg.deadzone_cm * 0.01f)
                {
                    float tau   = std::max(0.01f, cfg.smoothing_time_ms * 0.001f);
                    float alpha = 1.0f - std::exp(-dt / tau);
                    float step  = err * alpha;

                    float maxStep = cfg.max_speed_m_s * dt;
                    step = Clampf(step, -maxStep, maxStep);

                    if (appliedOffset + step >  cfg.max_offset_m)
                        step =  cfg.max_offset_m - appliedOffset;
                    if (appliedOffset + step < -cfg.max_offset_m)
                        step = -cfg.max_offset_m - appliedOffset;

                    if (std::fabs(step) > 0.0002f)
                    {
                        float matDelta = cfg.invert ? step : -step;
                        if (ApplyFloorDelta(matDelta))
                            appliedOffset += step;
                    }
                }
            }
        }
        InterlockedExchange(&g_stateCode, state);
        g_offsetCm = appliedOffset * 100.0f;

        // ---- Sleep to target rate -------------------------------------------
        float period = 1.0f / std::max(10.0f, cfg.update_hz);
        float spent  = std::chrono::duration<float>(SClock::now() - tNow).count();
        int   ms     = (int)((period - spent) * 1000.0f);
        if (ms > 0) Sleep((DWORD)ms);
    }

    // ---- Clean exit ----------------------------------------------------------
    if (g_connected)
    {
        if (restoreOnExit) RestoreFloor();
        vr::VR_Shutdown();
        InterlockedExchange(&g_connected, 0);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// GUI
// ---------------------------------------------------------------------------
static NOTIFYICONDATAA g_nid = {};
static bool  g_balloonShown = false;
static bool  g_autoChkInit  = false;

static HWND MakeCtl(HWND parent, const char* cls, const char* text, DWORD style,
                    int x, int y, int w, int h, int id)
{
    return CreateWindowExA(0, cls, text, WS_CHILD | WS_VISIBLE | style,
                           x, y, w, h, parent, (HMENU)(INT_PTR)id,
                           GetModuleHandleA(nullptr), nullptr);
}

static BOOL CALLBACK SetFontProc(HWND hwnd, LPARAM lp)
{
    SendMessageA(hwnd, WM_SETFONT, (WPARAM)lp, TRUE);
    return TRUE;
}

static void CreateControls(HWND h)
{
    MakeCtl(h, "STATIC", "SteamVR: waiting...", 0, 12, 12, 356, 18, IDC_STATUS1);
    MakeCtl(h, "STATIC", "", 0, 12, 32, 356, 18, IDC_STATUS2);

    MakeCtl(h, "BUTTON", "Height lock enabled  (F8)", BS_AUTOCHECKBOX, 12, 60, 250, 20, IDC_CHK_ENABLED);

    MakeCtl(h, "STATIC", "Target height (cm):", 0, 12, 92, 200, 18, IDC_LBL_HEIGHT);
    MakeCtl(h, "EDIT", "190", WS_BORDER | ES_AUTOHSCROLL, 300, 88, 64, 22, IDC_EDIT_HEIGHT);

    HWND track = CreateWindowExA(0, TRACKBAR_CLASSA, "", WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_AUTOTICKS,
                                 12, 114, 352, 30, h, (HMENU)(INT_PTR)IDC_TRACK,
                                 GetModuleHandleA(nullptr), nullptr);
    SendMessageA(track, TBM_SETRANGE, TRUE, MAKELPARAM(120, 220));
    SendMessageA(track, TBM_SETTICFREQ, 10, 0);
    SendMessageA(track, TBM_SETPOS, TRUE, 190);

    MakeCtl(h, "STATIC", "Smoothing (ms)  -  low = tight lock:", 0, 12, 156, 270, 18, IDC_LBL_SMOOTH);
    MakeCtl(h, "EDIT", "300", WS_BORDER | ES_AUTOHSCROLL, 300, 152, 64, 22, IDC_EDIT_SMOOTH);
    MakeCtl(h, "STATIC", "Deadzone (cm):", 0, 12, 184, 270, 18, IDC_LBL_DEAD);
    MakeCtl(h, "EDIT", "1.5", WS_BORDER | ES_AUTOHSCROLL, 300, 180, 64, 22, IDC_EDIT_DEAD);
    MakeCtl(h, "STATIC", "Max correction speed (m/s):", 0, 12, 212, 270, 18, IDC_LBL_SPEED);
    MakeCtl(h, "EDIT", "1.0", WS_BORDER | ES_AUTOHSCROLL, 300, 208, 64, 22, IDC_EDIT_SPEED);

    MakeCtl(h, "BUTTON", "Only adjust while the headset is worn", BS_AUTOCHECKBOX, 12, 244, 352, 20, IDC_CHK_WORN);
    MakeCtl(h, "BUTTON", "Invert correction direction (only if floor runs away)", BS_AUTOCHECKBOX, 12, 268, 352, 20, IDC_CHK_INVERT);
    MakeCtl(h, "BUTTON", "Restore real floor on exit", BS_AUTOCHECKBOX, 12, 292, 352, 20, IDC_CHK_RESTORE);
    MakeCtl(h, "BUTTON", "Start automatically with SteamVR", BS_AUTOCHECKBOX, 12, 316, 352, 20, IDC_CHK_AUTOSTART);

    MakeCtl(h, "BUTTON", "Apply && Save", BS_PUSHBUTTON, 12, 348, 150, 28, IDC_BTN_APPLY);
    MakeCtl(h, "BUTTON", "Restore real floor now  (F9)", BS_PUSHBUTTON, 174, 348, 190, 28, IDC_BTN_RESTORE);

    MakeCtl(h, "STATIC",
            "Hotkeys work in-game: F7 reload  |  F8 pause/resume  |  F9 restore.\n"
            "Closing this window keeps TrueHeight running in the tray.",
            0, 12, 386, 356, 34, IDC_HINT);

    EnumChildWindows(h, SetFontProc, (LPARAM)GetStockObject(DEFAULT_GUI_FONT));
}

static void GuiFromConfig(HWND h)
{
    Config c;
    EnterCriticalSection(&g_cfgLock);
    c = g_cfg;
    LeaveCriticalSection(&g_cfgLock);

    char b[64];
    sprintf(b, "%.0f", c.target_height_cm);  SetWindowTextA(GetDlgItem(h, IDC_EDIT_HEIGHT), b);
    sprintf(b, "%.0f", c.smoothing_time_ms); SetWindowTextA(GetDlgItem(h, IDC_EDIT_SMOOTH), b);
    sprintf(b, "%.1f", c.deadzone_cm);       SetWindowTextA(GetDlgItem(h, IDC_EDIT_DEAD), b);
    sprintf(b, "%.1f", c.max_speed_m_s);     SetWindowTextA(GetDlgItem(h, IDC_EDIT_SPEED), b);
    SendMessageA(GetDlgItem(h, IDC_TRACK), TBM_SETPOS, TRUE, (LPARAM)(LONG)(c.target_height_cm + 0.5f));
    CheckDlgButton(h, IDC_CHK_WORN,    c.only_when_worn  ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(h, IDC_CHK_INVERT,  c.invert          ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(h, IDC_CHK_RESTORE, c.restore_on_exit ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(h, IDC_CHK_ENABLED, g_enabled         ? BST_CHECKED : BST_UNCHECKED);
}

static float ReadEditFloat(HWND h, int id, float fallback)
{
    char b[64] = {};
    GetWindowTextA(GetDlgItem(h, id), b, sizeof(b) - 1);
    return ParseFloat(b, fallback);
}

static void ApplyFromGui(HWND h)
{
    Config c;
    EnterCriticalSection(&g_cfgLock);
    c = g_cfg;
    LeaveCriticalSection(&g_cfgLock);

    c.target_height_cm  = ReadEditFloat(h, IDC_EDIT_HEIGHT, c.target_height_cm);
    c.smoothing_time_ms = ReadEditFloat(h, IDC_EDIT_SMOOTH, c.smoothing_time_ms);
    c.deadzone_cm       = ReadEditFloat(h, IDC_EDIT_DEAD,   c.deadzone_cm);
    c.max_speed_m_s     = ReadEditFloat(h, IDC_EDIT_SPEED,  c.max_speed_m_s);
    c.only_when_worn    = IsDlgButtonChecked(h, IDC_CHK_WORN)    == BST_CHECKED;
    c.invert            = IsDlgButtonChecked(h, IDC_CHK_INVERT)  == BST_CHECKED;
    c.restore_on_exit   = IsDlgButtonChecked(h, IDC_CHK_RESTORE) == BST_CHECKED;
    SanitizeConfig(c);

    EnterCriticalSection(&g_cfgLock);
    g_cfg = c;
    LeaveCriticalSection(&g_cfgLock);
    SaveConfig(c);
    GuiFromConfig(h);   // reflect clamped values
}

static void TrayAdd(HWND h)
{
    g_nid = {};
    g_nid.cbSize = sizeof(g_nid);
    g_nid.hWnd = h;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WMAPP_TRAY;
    g_nid.hIcon = (HICON)LoadImageA(GetModuleHandleA(nullptr), MAKEINTRESOURCEA(IDI_APPICON),
                                    IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);
    lstrcpynA(g_nid.szTip, "TrueHeight - double-click to open", sizeof(g_nid.szTip));
    Shell_NotifyIconA(NIM_ADD, &g_nid);
}

static void TrayBalloonOnce()
{
    if (g_balloonShown) return;
    g_balloonShown = true;
    g_nid.uFlags |= NIF_INFO;
    lstrcpynA(g_nid.szInfoTitle, "TrueHeight is still running", sizeof(g_nid.szInfoTitle));
    lstrcpynA(g_nid.szInfo, "The height lock stays active in the system tray.", sizeof(g_nid.szInfo));
    g_nid.dwInfoFlags = NIIF_INFO;
    Shell_NotifyIconA(NIM_MODIFY, &g_nid);
    g_nid.uFlags &= ~NIF_INFO;
}

static void UpdateStatus(HWND h)
{
    char b[160];
    LONG st = g_stateCode;

    SetWindowTextA(GetDlgItem(h, IDC_STATUS1),
                   g_connected ? "SteamVR: connected" : "SteamVR: not running - waiting...");

    if (st == ST_LOCKED)
        sprintf(b, "Height: %.1f cm     Floor offset: %+.1f cm     [%s]",
                g_heightCm, g_offsetCm, kStates[st]);
    else
        sprintf(b, "Floor offset: %+.1f cm     [%s]", g_offsetCm, kStates[st]);
    SetWindowTextA(GetDlgItem(h, IDC_STATUS2), b);

    // reflect hotkey toggles
    UINT want = g_enabled ? BST_CHECKED : BST_UNCHECKED;
    if (IsDlgButtonChecked(h, IDC_CHK_ENABLED) != want)
        CheckDlgButton(h, IDC_CHK_ENABLED, want);

    // apply auto-launch state once per connection
    if (!g_autoChkInit && g_autoLaunch >= 0)
    {
        CheckDlgButton(h, IDC_CHK_AUTOSTART, g_autoLaunch ? BST_CHECKED : BST_UNCHECKED);
        g_autoChkInit = true;
    }
    if (!g_connected) g_autoChkInit = false;
}

static void ShowTrayMenu(HWND h)
{
    HMENU m = CreatePopupMenu();
    AppendMenuA(m, MF_STRING, IDM_TRAY_SHOW, "Settings");
    AppendMenuA(m, MF_STRING | (g_enabled ? MF_CHECKED : 0), IDM_TRAY_TOGGLE, "Height lock enabled");
    AppendMenuA(m, MF_STRING, IDM_TRAY_RESTORE, "Restore real floor");
    AppendMenuA(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuA(m, MF_STRING, IDM_TRAY_QUIT, "Quit");
    POINT p; GetCursorPos(&p);
    SetForegroundWindow(h);
    TrackPopupMenu(m, TPM_RIGHTBUTTON, p.x, p.y, 0, h, nullptr);
    PostMessageA(h, WM_NULL, 0, 0);
    DestroyMenu(m);
}

static LRESULT CALLBACK WndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_CREATE:
        CreateControls(h);
        GuiFromConfig(h);
        TrayAdd(h);
        SetTimer(h, 1, 250, nullptr);
        return 0;

    case WM_TIMER:
        UpdateStatus(h);
        return 0;

    case WM_HSCROLL:
        if ((HWND)lp == GetDlgItem(h, IDC_TRACK))
        {
            LONG pos = (LONG)SendMessageA((HWND)lp, TBM_GETPOS, 0, 0);
            char b[16]; sprintf(b, "%ld", (long)pos);
            SetWindowTextA(GetDlgItem(h, IDC_EDIT_HEIGHT), b);
            EnterCriticalSection(&g_cfgLock);
            g_cfg.target_height_cm = (float)pos;   // live apply while sliding
            LeaveCriticalSection(&g_cfgLock);
        }
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wp))
        {
        case IDC_CHK_ENABLED:
            InterlockedExchange(&g_enabled,
                IsDlgButtonChecked(h, IDC_CHK_ENABLED) == BST_CHECKED ? 1 : 0);
            return 0;
        case IDC_BTN_APPLY:
            ApplyFromGui(h);
            return 0;
        case IDC_BTN_RESTORE:
        case IDM_TRAY_RESTORE:
            InterlockedExchange(&g_reqRestore, 1);
            return 0;
        case IDC_CHK_AUTOSTART:
        {
            bool want = IsDlgButtonChecked(h, IDC_CHK_AUTOSTART) == BST_CHECKED;
            std::string err;
            if (!SetAutostart(want, err))
            {
                CheckDlgButton(h, IDC_CHK_AUTOSTART, want ? BST_UNCHECKED : BST_CHECKED);
                MessageBoxA(h, err.c_str(), kAppName, MB_ICONINFORMATION);
            }
            return 0;
        }
        case IDM_TRAY_SHOW:
            ShowWindow(h, SW_SHOW); ShowWindow(h, SW_RESTORE); SetForegroundWindow(h);
            return 0;
        case IDM_TRAY_TOGGLE:
            InterlockedExchange(&g_enabled, g_enabled ? 0 : 1);
            return 0;
        case IDM_TRAY_QUIT:
            DestroyWindow(h);
            return 0;
        }
        break;

    case WMAPP_TRAY:
        if (lp == WM_LBUTTONDBLCLK)
        { ShowWindow(h, SW_SHOW); ShowWindow(h, SW_RESTORE); SetForegroundWindow(h); }
        else if (lp == WM_RBUTTONUP)
            ShowTrayMenu(h);
        return 0;

    case WMAPP_SHOW:
        ShowWindow(h, SW_SHOW); ShowWindow(h, SW_RESTORE); SetForegroundWindow(h);
        return 0;

    case WM_CLOSE:                 // close button -> hide to tray
        ShowWindow(h, SW_HIDE);
        TrayBalloonOnce();
        return 0;

    case WM_DESTROY:
        KillTimer(h, 1);
        InterlockedExchange(&g_stop, 1);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(h, msg, wp, lp);
}

// ---------------------------------------------------------------------------
// CLI registration mode (no SteamVR-side GUI needed)
// ---------------------------------------------------------------------------
static int CliRegister(bool install)
{
    vr::EVRInitError err = vr::VRInitError_None;
    vr::VR_Init(&err, vr::VRApplication_Utility);
    if (err != vr::VRInitError_None)
    {
        MessageBoxA(nullptr, vr::VR_GetVRInitErrorAsEnglishDescription(err), kAppName, MB_ICONERROR);
        return 1;
    }
    std::string manifest = ExeDir() + "\\trueheight.vrmanifest";
    if (install)
    {
        vr::VRApplications()->AddApplicationManifest(manifest.c_str());
        vr::VRApplications()->SetApplicationAutoLaunch(kAppKey, true);
        MessageBoxA(nullptr, "Registered. TrueHeight will auto-start with SteamVR.", kAppName, MB_OK);
    }
    else
    {
        vr::VRApplications()->SetApplicationAutoLaunch(kAppKey, false);
        vr::VRApplications()->RemoveApplicationManifest(manifest.c_str());
        MessageBoxA(nullptr, "Unregistered.", kAppName, MB_OK);
    }
    vr::VR_Shutdown();
    return 0;
}

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR lpCmdLine, int)
{
    if (lpCmdLine && strstr(lpCmdLine, "--register"))   return CliRegister(true);
    if (lpCmdLine && strstr(lpCmdLine, "--unregister")) return CliRegister(false);

    // single instance: focus the existing window instead
    HANDLE mutex = CreateMutexA(nullptr, TRUE, "Local\\TrueHeightSingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS)
    {
        HWND prev = FindWindowA(kWndClass, nullptr);
        if (prev) PostMessageA(prev, WMAPP_SHOW, 0, 0);
        return 0;
    }

    InitializeCriticalSection(&g_cfgLock);
    LoadConfig(g_cfg);
    InterlockedExchange(&g_enabled, g_cfg.start_enabled ? 1 : 0);

    timeBeginPeriod(1);

    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_BAR_CLASSES };
    InitCommonControlsEx(&icc);

    WNDCLASSA wc = {};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.lpszClassName = kWndClass;
    wc.hIcon         = LoadIconA(hInst, MAKEINTRESOURCEA(IDI_APPICON));
    wc.hCursor       = LoadCursorA(nullptr, MAKEINTRESOURCEA(32512)); // IDC_ARROW
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    RegisterClassA(&wc);

    RECT r = { 0, 0, 376, 430 };
    AdjustWindowRect(&r, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
    char title[64];
    sprintf(title, "TrueHeight %s", kAppVersion);
    g_hwnd = CreateWindowExA(0, kWndClass, title,
                             WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                             CW_USEDEFAULT, CW_USEDEFAULT,
                             r.right - r.left, r.bottom - r.top,
                             nullptr, nullptr, hInst, nullptr);
    ShowWindow(g_hwnd, SW_SHOW);

    HANDLE worker = CreateThread(nullptr, 0, VrWorker, nullptr, 0, nullptr);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0) > 0)
    {
        if (!IsDialogMessageA(g_hwnd, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }

    // shutdown: worker restores the floor and disconnects
    InterlockedExchange(&g_stop, 1);
    if (worker)
    {
        WaitForSingleObject(worker, 5000);
        CloseHandle(worker);
    }
    Shell_NotifyIconA(NIM_DELETE, &g_nid);
    timeEndPeriod(1);
    DeleteCriticalSection(&g_cfgLock);
    if (mutex) { ReleaseMutex(mutex); CloseHandle(mutex); }
    return 0;
}
