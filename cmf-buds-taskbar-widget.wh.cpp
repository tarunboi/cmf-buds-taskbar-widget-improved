// ==WindhawkMod==
// @id              cmf-buds-taskbar-widget
// @name            CMF Buds Pro 2 Taskbar Battery Widget
// @description     Minimalist transparent taskbar battery widget and ANC controller for CMF Buds Pro 2 on Windows 11 (connected-only, taskbar-synced, optimized)
// @version         1.4.4
// @author          tarunboi
// @github          https://github.com/tarunboi
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lws2_32 -ld2d1 -ldwrite -ldwmapi -lole32 -lgdi32 -lshell32 -lwindowscodecs -ladvapi32
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# CMF Buds Pro 2 Taskbar Battery Widget (v1.4.4)

Optimized, strictly connected-only Windhawk mod for CMF Buds Pro 2 battery
monitoring and ANC control on Windows 11/10.

- **Author (v1.3.0–v1.4.4 improvements):** Tarun Soni (`tarunboi`) — AI-assisted optimization
- **Based on:** `D1verlin/windhawk-cmf-buds-pro-2` (MIT License)

## Key Improvements
- **Explorer crash fix (`0x40000015`) & shell-only guard (v1.4.4):** Replaces
  global `std::thread` / `std::mutex` / `std::shared_mutex` with Win32 `HANDLE`
  (`CreateThread`) and `SRWLOCK` so transient `explorer.exe` processes exiting
  via `ExitProcess` never trigger `std::terminate()` in `libc++.whl`. Only the
  single `explorer.exe` process owning `Shell_TrayWnd` launches UI and Bluetooth
  threads, and both thread entry points catch exceptions safely.
- **Auto-hide taskbar rise fix (v1.4.4):** Stops treating maximized
  (`IsZoomed`) windows as fullscreen when `ABS_AUTOHIDE` sets
  `rcWork == rcMonitor`, and keeps the pill visible whenever the auto-hide
  taskbar itself is visibly raised above the screen edge.
- **ANC mode dot fix (v1.4.4):** Parses `0x401E` and `0xE003` as 3-byte
  `(type, value, 0)` TLV records (supporting `[01 <mode> 00 02 01 00]`,
  `[01 <mode> 00]`, and legacy `[02 01 00 01 <mode> 00]`) instead of reading
  fixed offset `p[4]` (which is always `0x01` in two-record responses and
  snapped the active dot back to `ANC`). Waits `300 ms` before `0xC01E`
  read-back and ignores unrecognized mode bytes.
- **Persistent last-known case battery & timestamps (v1.4.3):** Saves the latest
  valid case battery percentage and timestamp via Windhawk mod storage
  (`Wh_SetIntValue` / `Wh_SetStringValue`), retries once shortly after connect
  if the first frame omits the case, displays the last-known case percentage in
  the flyout (dimmed when cached), and shows when the battery and case values
  were last updated. The taskbar pill shows only Left & Right earbud levels.
- **Readable translucent pill background (v1.4.1):** Rounded black pill
  background (default `75%` opacity via `pillBgOpacity`, subtle hairline border)
  so icons and percentages stay legible over bright text/windows behind the taskbar.
- **Independent flyout with 1s leave delay (v1.4.1):** Sliding/auto-hiding the
  taskbar no longer closes the open controls flyout. It stays open while your
  cursor is over the flyout or widget and closes 1 second after the cursor leaves.
- **Real-time taskbar auto-hide sync (v1.4.0):** Tracks `Shell_TrayWnd` with
  `SetWinEventHook` (`EVENT_OBJECT_LOCATIONCHANGE`, `EVENT_OBJECT_SHOW`/`HIDE`)
  plus a short 60 FPS burst timer only while sliding, so the widget rises,
  slides down, and clips cleanly at the monitor edge in sync with the taskbar
  (zero Direct2D redraws during slides, auto-closes flyout when hidden).
- **Strictly connected-only visibility:** Centralized `ShouldShowTaskbarPill()`
  check enforcing `showTaskbarPill`, valid non-fullscreen taskbar, live BT
  connection, and valid battery data; clears stale state and hides both pill
  and flyout on disconnect.
- **Instant disconnect detection:** Dynamically checks `BluetoothGetDeviceInfo`
  (`bthprops.cpl`) every 2s so closing the case lid or disconnecting in Windows
  Settings hides the widget promptly and stops radio-waking connect retries.
- **Event-driven RFCOMM worker:** Uses `WSAEventSelect` +
  `WSAWaitForMultipleEvents` instead of a 20 Hz polling loop and 10s blocking
  connect waits.
- **Thread-safe non-blocking UI:** ANC switches and sync requests go through
  atomics to the worker thread; fixes concurrent `send()` and `g_opId` races.
- **Low idle overhead:** Stops `IDT_UI_TICK_TIMER` when disconnected/disabled,
  caches DirectWrite formats and Direct2D brushes, removes asset reloads from
  flyout open, skips redundant `SetWindowPos` and redraws, and gates disk
  logging behind `enableDebugLog` (default `false`, 512 KB cap).
- **Bug fixes:** Restores `g_hPillOldBmp` before deleting the DIB section,
  handles `D2DERR_RECREATE_TARGET`, fixes the `EnumChildWindows` Widgets search
  bug, validates frame headers & CRC-16/MODBUS, filters absent-bud values > 100,
  and adds proper UTF-8 registry name decoding.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- showTaskbarPill: true
  $name: "Показывать виджет на панели задач"
  $description: "Минималистичный индикатор батареи наушников и кейса на панели задач"
- pillPosition: "left_auto"
  $name: "Позиционирование"
  $description: "left_auto: автоматически слева с учетом виджетов Windows, left_fixed: фиксированный отступ слева, tray_left: перед системным треем"
  $options:
    - left_auto: "Слева (с авто-обходом виджетов Windows)"
    - left_fixed: "Слева с фиксированным отступом"
    - tray_left: "Справа (перед системным треем)"
- pillLeftOffset: 16
  $name: "Отступ от левого края / виджетов (px)"
  $description: "Расстояние в пикселях от левого края панели задач, правого края виджета погоды или левого края системного трея"
- pillYOffset: 0
  $name: "Смещение по вертикали Y (px)"
  $description: "Тонкая подстройка: смещение вверх (-) или вниз (+)"
- hideWhenDisconnected: true
  $name: "Показывать только при подключении"
  $description: "Виджет отображается на панели задач только когда наушники подключены (и скрывается вместе с окном управления при отключении или закрытии кейса)"
- showCaseBattery: true
  $name: "Показывать заряд кейса в меню"
  $description: "Отображать заряд кейса в выпадающем меню управления (на панели задач отображаются только L и R)"
- pillBgOpacity: 75
  $name: "Непрозрачность фона виджета (%)"
  $description: "Плотность чёрной подложки под виджетом для читаемости (0 = прозрачный фон, 75 = по умолчанию, 100 = сплошной чёрный)"
- deviceMac: "auto"
  $name: "MAC-адрес CMF Buds"
  $description: "auto для авто-поиска парных CMF/Nothing Buds или конкретный MAC (например 2C:BE:EE:C1:D9:2B)"
- pollIntervalSec: 30
  $name: "Интервал опроса батареи (сек)"
  $description: "Периодичность фонового запроса статуса батареи (наушники также присылают события автономно)"
- enableDebugLog: false
  $name: "Отладочный лог в файл"
  $description: "Писать журнал диагностики в %TEMP%\\cmf-buds-widget.log (с ограничением размера до 512 КБ)"
*/
// ==/WindhawkModSettings==

#include <winsock2.h>
#include <ws2bth.h>
#include <windows.h>
#ifndef WH_STANDALONE_RUNNER
#include <windhawk_api.h>
#endif
#include <windowsx.h>
#include <dwmapi.h>
#ifdef DrawText
#undef DrawText
#endif
#include <d2d1.h>
#include <dwrite.h>
#include <wincodec.h>
#include <shellapi.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <ctime>
#include <cwchar>
#include <cwctype>
#include <string>
#include <vector>

template <typename T>
static inline void SafeRelease(T*& p) {
    if (p) {
        p->Release();
        p = nullptr;
    }
}

// Improvement (v1.4.4): Native SRWLOCK wrappers have zero C++ atexit destructors,
// preventing libc++ abort/terminate crashes during ExitProcess / DLL_PROCESS_DETACH.
struct SrwSharedGuard {
    SRWLOCK& lock;
    explicit SrwSharedGuard(SRWLOCK& l) : lock(l) { AcquireSRWLockShared(&lock); }
    ~SrwSharedGuard() { ReleaseSRWLockShared(&lock); }
    SrwSharedGuard(const SrwSharedGuard&) = delete;
    SrwSharedGuard& operator=(const SrwSharedGuard&) = delete;
};

struct SrwExclusiveGuard {
    SRWLOCK& lock;
    explicit SrwExclusiveGuard(SRWLOCK& l) : lock(l) { AcquireSRWLockExclusive(&lock); }
    ~SrwExclusiveGuard() { ReleaseSRWLockExclusive(&lock); }
    SrwExclusiveGuard(const SrwExclusiveGuard&) = delete;
    SrwExclusiveGuard& operator=(const SrwExclusiveGuard&) = delete;
};

// --- Debug Logging ---
// Improvement (v1.3.0 / v1.4.4): Disk logging is opt-in (enableDebugLog = false),
// guarded by SRWLOCK with a fixed char buffer (no static C++ destructors), and capped at 512 KB.
static std::atomic<bool> g_enableDebugLog{false};
static SRWLOCK g_logLock = SRWLOCK_INIT;

static void WriteDebugLog(const wchar_t* fmt, ...) {
    const bool logToFile = g_enableDebugLog.load(std::memory_order_relaxed);
#ifdef WH_STANDALONE_RUNNER
    if (!logToFile) return;
#endif

    wchar_t buf[1024];
    va_list args;
    va_start(args, fmt);
    _vsnwprintf_s(buf, ARRAYSIZE(buf), _TRUNCATE, fmt, args);
    va_end(args);

#ifndef WH_STANDALONE_RUNNER
    Wh_Log(L"%ls", buf);
#endif

    if (!logToFile) return;

    SrwExclusiveGuard lock(g_logLock);
    static wchar_t s_logFile[MAX_PATH] = {};
    if (s_logFile[0] == L'\0') {
        wchar_t tempPath[MAX_PATH] = {};
        if (GetTempPathW(MAX_PATH, tempPath)) {
            swprintf_s(s_logFile, L"%lscmf-buds-widget.log", tempPath);
        } else {
            return;
        }
    }

    const wchar_t* mode = L"a, ccs=UTF-8";
    WIN32_FILE_ATTRIBUTE_DATA fad = {};
    if (GetFileAttributesExW(s_logFile, GetFileExInfoStandard, &fad)) {
        ULONGLONG sz = (static_cast<ULONGLONG>(fad.nFileSizeHigh) << 32) | fad.nFileSizeLow;
        if (sz > 512ULL * 1024ULL) {
            mode = L"w, ccs=UTF-8";
        }
    }

    FILE* f = _wfopen(s_logFile, mode);
    if (f) {
        time_t t = time(nullptr);
        struct tm tmInfo = {};
        localtime_s(&tmInfo, &t);
        wchar_t timeBuf[32];
        wcsftime(timeBuf, ARRAYSIZE(timeBuf), L"[%H:%M:%S] ", &tmInfo);
        fputws(timeBuf, f);
        fputws(buf, f);
        fputws(L"\n", f);
        fclose(f);
    }
}

// --- DWM Window Backdrop Constants (Windows 11) ---
#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif

#ifndef DWMWA_SYSTEMBACKDROP_TYPE
#define DWMWA_SYSTEMBACKDROP_TYPE 38
#endif

#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif

#ifndef DWMSBT_TRANSIENTWINDOW
#define DWMSBT_TRANSIENTWINDOW 3 // Acrylic
#endif

#ifndef DWMWCP_ROUND
#define DWMWCP_ROUND 2
#endif

// --- SetWindowCompositionAttribute Definitions ---
typedef enum _ACCENT_STATE {
    ACCENT_DISABLED = 0,
    ACCENT_ENABLE_GRADIENT = 1,
    ACCENT_ENABLE_TRANSPARENTGRADIENT = 2,
    ACCENT_ENABLE_BLURBEHIND = 3,
    ACCENT_ENABLE_ACRYLICBLURBEHIND = 4,
    ACCENT_ENABLE_HOSTBACKDROP = 5,
    ACCENT_INVALID_STATE = 6
} ACCENT_STATE;

typedef struct _ACCENT_POLICY {
    ACCENT_STATE AccentState;
    DWORD AccentFlags;
    DWORD GradientColor;
    DWORD AnimationId;
} ACCENT_POLICY;

typedef struct _WINDOWCOMPOSITIONATTRIBDATA {
    DWORD Attrib;
    PVOID pvData;
    SIZE_T cbData;
} WINDOWCOMPOSITIONATTRIBDATA;

typedef BOOL(WINAPI* pfnSetWindowCompositionAttribute)(HWND, WINDOWCOMPOSITIONATTRIBDATA*);

// --- Dynamic bthprops.cpl ABI for Bluetooth ACL Link-State Checks ---
// Improvement (v1.3.0): Loaded dynamically via LoadLibraryW so no extra -lbthprops
// import library is required. Lets the worker detect disconnected earbuds instantly
// and avoid spamming RFCOMM connect() (which wakes the radio and blocks up to 10s).
struct BT_DEVICE_INFO_COMPAT {
    DWORD dwSize;
    ULONGLONG Address;
    ULONG ulClassofDevice;
    BOOL fConnected;
    BOOL fRemembered;
    BOOL fAuthenticated;
    SYSTEMTIME stLastSeen;
    SYSTEMTIME stLastUsed;
    WCHAR szName[248];
};
static_assert(offsetof(BT_DEVICE_INFO_COMPAT, Address) == 8, "Unexpected Address offset");
static_assert(offsetof(BT_DEVICE_INFO_COMPAT, fConnected) == 20, "Unexpected fConnected offset");
static_assert(sizeof(BT_DEVICE_INFO_COMPAT) == 560, "Unexpected BLUETOOTH_DEVICE_INFO size");

typedef DWORD(WINAPI* pfnBluetoothGetDeviceInfo)(HANDLE hRadio, BT_DEVICE_INFO_COMPAT* pbtdi);

enum class BtLinkState {
    Unknown,
    Disconnected,
    Connected
};

static ULONGLONG MacBytesToBtAddr(const unsigned char mac[6]) {
    ULONGLONG addr = 0;
    for (int i = 0; i < 6; ++i) {
        addr = (addr << 8) | mac[i];
    }
    return addr;
}

static BtLinkState QueryBtLinkState(pfnBluetoothGetDeviceInfo pGetDevInfo, const unsigned char mac[6]) {
    if (!pGetDevInfo) return BtLinkState::Unknown;

    BT_DEVICE_INFO_COMPAT info = {};
    info.dwSize = sizeof(info);
    info.Address = MacBytesToBtAddr(mac);

    DWORD res = pGetDevInfo(nullptr, &info);
    if (res == ERROR_SUCCESS) {
        return info.fConnected ? BtLinkState::Connected : BtLinkState::Disconnected;
    }
    if (res == ERROR_NOT_FOUND || res == ERROR_NO_MORE_ITEMS) {
        return BtLinkState::Disconnected;
    }
    return BtLinkState::Unknown;
}

static float UiScale(HWND h) {
    UINT d = h ? GetDpiForWindow(h) : 96;
    return d ? static_cast<float>(d) / 96.0f : 1.0f;
}

static void ApplyAcrylicBlur(HWND hWnd, DWORD gradientColor) {
    BOOL darkMode = TRUE;
    DwmSetWindowAttribute(hWnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &darkMode, sizeof(darkMode));

    DWORD cornerPref = DWMWCP_ROUND;
    DwmSetWindowAttribute(hWnd, DWMWA_WINDOW_CORNER_PREFERENCE, &cornerPref, sizeof(cornerPref));

    MARGINS margins = { -1, -1, -1, -1 };
    DwmExtendFrameIntoClientArea(hWnd, &margins);

    DWORD backdropType = DWMSBT_TRANSIENTWINDOW; // Acrylic
    DwmSetWindowAttribute(hWnd, DWMWA_SYSTEMBACKDROP_TYPE, &backdropType, sizeof(backdropType));

    HMODULE hUser = GetModuleHandleW(L"user32.dll");
    if (hUser) {
        auto pSetWindowCompositionAttribute =
            reinterpret_cast<pfnSetWindowCompositionAttribute>(GetProcAddress(hUser, "SetWindowCompositionAttribute"));
        if (pSetWindowCompositionAttribute) {
            ACCENT_POLICY policy = {};
            policy.AccentState = ACCENT_ENABLE_ACRYLICBLURBEHIND;
            policy.AccentFlags = 0; // Pure minimal: ZERO borders!
            policy.GradientColor = gradientColor;
            WINDOWCOMPOSITIONATTRIBDATA data = {};
            data.Attrib = 19;
            data.pvData = &policy;
            data.cbData = sizeof(policy);
            pSetWindowCompositionAttribute(hWnd, &data);
        }
    }
}

// --- Mod Settings Structure ---
struct ModSettings {
    bool showTaskbarPill = true;
    std::wstring pillPosition = L"left_auto";
    int pillLeftOffset = 16;
    int pillYOffset = 0;
    bool hideWhenDisconnected = true;
    bool showCaseBattery = true;
    int pillBgOpacity = 75;
    std::wstring deviceMac = L"auto";
    int pollIntervalSec = 30;
    bool enableDebugLog = false;
};

// --- Earbuds Data Snapshot ---
struct BudsBatteryState {
    bool connected = false;
    bool hasData = false;
    int batteryLeft = -1;
    int batteryRight = -1;
    int batteryCase = -1;            // Live case battery (-1 when case lid is closed / asleep)
    int lastKnownCaseBattery = -1;   // Persisted last valid case battery (shown when case is asleep)
    bool caseIsLive = false;         // True when batteryCase came from a live frame
    time_t lastKnownCaseUpdated = 0; // Wall-clock timestamp of lastKnownCaseBattery
    bool chargingLeft = false;
    bool chargingRight = false;
    bool chargingCase = false;
    int ancMode = 3; // 1 = ANC Active, 2 = Transparency, 3 = Off
    std::wstring deviceName = L"CMF Buds Pro 2";
    std::wstring deviceMac;
    time_t lastUpdated = 0;
};

// Improvement (v1.3.0 / v1.4.3): Wipe live battery/charging/ANC state on disconnect,
// while preserving lastKnownCaseBattery and its timestamp so the closed case reading remains visible.
static void ResetConnectionStateLocked(BudsBatteryState& st) {
    st.connected = false;
    st.hasData = false;
    st.batteryLeft = -1;
    st.batteryRight = -1;
    st.batteryCase = -1;
    st.caseIsLive = false;
    st.chargingLeft = false;
    st.chargingRight = false;
    st.chargingCase = false;
    st.ancMode = 3;
    st.lastUpdated = 0;
}

static int GetEffectiveCaseBattery(const BudsBatteryState& st, bool* outIsLive = nullptr) {
    bool live = (st.caseIsLive && st.batteryCase >= 0);
    if (outIsLive) *outIsLive = live;
    return live ? st.batteryCase : st.lastKnownCaseBattery;
}

static std::wstring FormatTimeHHMM(time_t t) {
    if (t <= 0) return L"--:--";
    struct tm tmInfo = {};
    if (localtime_s(&tmInfo, &t) != 0) return L"--:--";
    wchar_t buf[16] = {};
    wcsftime(buf, ARRAYSIZE(buf), L"%H:%M", &tmInfo);
    return buf;
}

static std::wstring FormatRelativeAge(time_t t, time_t now) {
    if (t <= 0) return L"";
    long long diff = static_cast<long long>(now) - static_cast<long long>(t);
    if (diff < 0) diff = 0;
    if (diff < 60) return L"JUST NOW";
    if (diff < 3600) {
        wchar_t buf[24];
        swprintf_s(buf, L"%lldm AGO", diff / 60);
        return buf;
    }
    if (diff < 86400) {
        wchar_t buf[24];
        swprintf_s(buf, L"%lldh AGO", diff / 3600);
        return buf;
    }
    wchar_t buf[24];
    swprintf_s(buf, L"%lldd AGO", diff / 86400);
    return buf;
}

// --- Global State ---
static ModSettings g_settings;
static SRWLOCK g_settingsLock = SRWLOCK_INIT;
static std::atomic<uint64_t> g_btSettingsVersion{1};

static BudsBatteryState g_state;
static SRWLOCK g_stateLock = SRWLOCK_INIT;

// Declared after g_state / g_stateLock so both are in scope.
static void SaveLastKnownCaseBattery(int pct, time_t updatedAt) {
#ifndef WH_STANDALONE_RUNNER
    if (pct < 0 || pct > 100 || updatedAt <= 0) return;
    Wh_SetIntValue(L"lastCaseBattery", pct);
    std::wstring ts = std::to_wstring(static_cast<unsigned long long>(updatedAt));
    Wh_SetStringValue(L"lastCaseUpdated", ts.c_str());
#else
    (void)pct;
    (void)updatedAt;
#endif
}

static void LoadLastKnownCaseBattery() {
#ifndef WH_STANDALONE_RUNNER
    int pct = Wh_GetIntValue(L"lastCaseBattery", -1);
    if (pct >= 0 && pct <= 100) {
        wchar_t tsBuf[32] = {};
        time_t ts = 0;
        if (Wh_GetStringValue(L"lastCaseUpdated", tsBuf, ARRAYSIZE(tsBuf)) > 0) {
            ts = static_cast<time_t>(_wcstoui64(tsBuf, nullptr, 10));
        }
        SrwExclusiveGuard lock(g_stateLock);
        g_state.lastKnownCaseBattery = pct;
        g_state.lastKnownCaseUpdated = ts;
        WriteDebugLog(L"Loaded cached case battery: %d%% (ts=%llu)",
                      pct, static_cast<unsigned long long>(ts));
    }
#endif
}

static HANDLE g_stopEvent = nullptr;
static HANDLE g_wakeEvent = nullptr;
// Improvement (v1.3.0): Lock-free command handoff keeps all socket send() calls
// strictly on the Bluetooth worker thread (no UI stalls, no g_opId/stream races).
static std::atomic<int> g_pendingAncMode{0};
static std::atomic<bool> g_forceSyncRequested{false};

// UI Handles & Win32 Thread Handle (v1.4.4: no global std::thread -> zero std::terminate on ExitProcess)
static std::atomic<HWND> g_hTrayWnd{nullptr};
static HWND g_hFlyoutWnd = nullptr;
static HWND g_hTaskbarPillWnd = nullptr;
static HANDLE g_uiThread = nullptr;
static std::atomic<DWORD> g_uiThreadId{0};
static UINT g_uTaskbarRestartMsg = 0;
static bool g_tickTimerActive = false;

static const UINT WM_APP_DATA_UPDATED = WM_APP + 101;
static const UINT_PTR IDT_UI_TICK_TIMER = 1001;
static const UINT_PTR IDT_TASKBAR_SYNC_TIMER = 1002; // Short 60fps burst timer only during taskbar slide animations
static const UINT_PTR IDT_FLYOUT_HOVER_TIMER = 1003; // Tracks cursor while flyout is open (1s leave-to-close)
static const DWORD FLYOUT_LEAVE_CLOSE_DELAY_MS = 1000;

// Taskbar auto-hide sync hooks & animation state (v1.4.0)
static HWINEVENTHOOK g_hTaskbarLocHook = nullptr;
static HWINEVENTHOOK g_hTaskbarVisHook = nullptr;
static HWND g_hHookedTaskbar = nullptr;
static bool g_animTimerActive = false;
static RECT g_lastAnimTbRect = {};
static int g_tbStableTicks = 0;
static bool g_widgetsCacheValid = false;
static int g_cachedWidgetsLeft = 0;
static int g_cachedWidgetsRight = 0;
static int g_cachedWidgetsTbLeft = 0;
static int g_cachedWidgetsTbRight = 0;

// Flyout cursor-leave close state (v1.4.1)
static bool g_flyoutHoverTimerActive = false;
static ULONGLONG g_flyoutCursorLeftAt = 0;
static time_t g_lastFlyoutMinRendered = 0;

// Cached Pill Placement & Cropping (supports smooth clipping at monitor edges during slide)
struct PillPlacement {
    bool valid = false;
    bool dibReady = false;
    int fullW = 0;
    int fullH = 0;
    int visX = -9999;
    int visY = -9999;
    int srcX = 0;
    int srcY = 0;
    int visW = 0;
    int visH = 0;
};
static PillPlacement g_pillPlace;

// Hover & Press State
static bool g_pillHovered = false;
static int g_flyoutHoveredBtn = 0; // 1=ANC, 2=Transparency, 3=Off, 4=Sync
static int g_flyoutPressedBtn = 0;

// Direct2D, DirectWrite & WIC Interfaces
static ID2D1Factory* g_pD2DFactory = nullptr;
static IDWriteFactory* g_pDWriteFactory = nullptr;
static IWICImagingFactory* g_pWICFactory = nullptr;

// Improvement (v1.3.0): Device-independent text formats are created once per UI thread.
static IDWriteTextFormat* g_pFmtPill = nullptr;
static IDWriteTextFormat* g_pFmtFlyoutTitle = nullptr;
static IDWriteTextFormat* g_pFmtFlyoutPct = nullptr;
static IDWriteTextFormat* g_pFmtFlyoutStatus = nullptr;
static IDWriteTextFormat* g_pFmtFlyoutLabel = nullptr;
static IDWriteTextFormat* g_pFmtFlyoutBtn = nullptr;
static IDWriteTextFormat* g_pFmtFlyoutMeta = nullptr;

// Flyout Render Target & Cached Brushes/Bitmaps
static ID2D1HwndRenderTarget* g_pRenderTargetFlyout = nullptr;
static ID2D1Bitmap* g_pBmpFlyoutLeft = nullptr;
static ID2D1Bitmap* g_pBmpFlyoutRight = nullptr;
static ID2D1Bitmap* g_pBmpFlyoutCase = nullptr;
static ID2D1SolidColorBrush* g_pFlyoutWhiteBrush = nullptr;
static ID2D1SolidColorBrush* g_pFlyoutMutedBrush = nullptr;
static ID2D1SolidColorBrush* g_pFlyoutRedBrush = nullptr;
static ID2D1SolidColorBrush* g_pFlyoutBarTrackBrush = nullptr;
static ID2D1SolidColorBrush* g_pFlyoutHoverBrush = nullptr;
static ID2D1SolidColorBrush* g_pFlyoutPressBrush = nullptr;

// Pill Render Target & Cached Brushes/Bitmaps/GDI Backing DIB
static ID2D1DCRenderTarget* g_pDCRenderTargetPill = nullptr;
static ID2D1Bitmap* g_pBmpPillLeft = nullptr;
static ID2D1Bitmap* g_pBmpPillRight = nullptr;
static ID2D1SolidColorBrush* g_pPillWhiteBrush = nullptr;
static ID2D1SolidColorBrush* g_pPillHoverBrush = nullptr;
static ID2D1SolidColorBrush* g_pPillBgBrush = nullptr;
static ID2D1SolidColorBrush* g_pPillBorderBrush = nullptr;
static HDC g_hPillMemDC = nullptr;
static HBITMAP g_hPillDIB = nullptr;
static HGDIOBJ g_hPillOldBmp = nullptr; // Saved so DeleteObject(g_hPillDIB) succeeds cleanly
static unsigned int* g_pPillBits = nullptr;
static int g_pillDIBW = 0;
static int g_pillDIBH = 0;

// Forward Declarations
static void PositionTaskbarPill(HWND hWnd, bool forceRender, bool refreshWidgets = false);
static bool RenderPillBitmap(HWND hWnd, const BudsBatteryState& state, bool showCase, int bgOpacity, int fullW, int fullH);
static bool PresentPillWindow(HWND hWnd, const PillPlacement& p);
static bool RenderPillCurrent(HWND hWnd);
static void HidePill(bool hideFlyout);
static void CloseFlyout();
static void StartFlyoutHoverTimer();
static bool PtInWindowRect(HWND hWnd, const POINT& pt);
static void UnhookTaskbarHooks();
static void EnsureTaskbarHooks(HWND hTaskbar);
static void StartTaskbarAnimBurstTimer();
static void StopTaskbarAnimBurstTimer();
static void ToggleFlyout();
static void DiscardPillResources();
static void DiscardFlyoutResources();
static void DiscardDirect2DResources();
static void ReloadAssets();
static void PostDataUpdated();
static void RequestAncChange(int targetMode);
static void RequestForceSync();

static void PostDataUpdated() {
    HWND hTray = g_hTrayWnd.load(std::memory_order_acquire);
    if (hTray && IsWindow(hTray)) {
        PostMessageW(hTray, WM_APP_DATA_UPDATED, 0, 0);
    }
}

static void RequestAncChange(int targetMode) {
    if (targetMode < 1 || targetMode > 3) return;
    g_pendingAncMode.store(targetMode, std::memory_order_release);
    if (g_wakeEvent) SetEvent(g_wakeEvent);
}

static void RequestForceSync() {
    g_forceSyncRequested.store(true, std::memory_order_release);
    if (g_wakeEvent) SetEvent(g_wakeEvent);
}

// --- String Helpers ---
static std::wstring TrimWhitespace(const std::wstring& s) {
    size_t start = 0;
    while (start < s.size() && iswspace(s[start])) ++start;
    size_t end = s.size();
    while (end > start && iswspace(s[end - 1])) --end;
    return s.substr(start, end - start);
}

static std::wstring Utf8ToWide(const char* bytes, size_t len) {
    while (len > 0 && bytes[len - 1] == '\0') --len;
    if (len == 0) return L"";
    int needed = MultiByteToWideChar(CP_UTF8, 0, bytes, static_cast<int>(len), nullptr, 0);
    if (needed <= 0) return L"";
    std::wstring out(static_cast<size_t>(needed), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, bytes, static_cast<int>(len), &out[0], needed);
    return out;
}

// --- Find Asset File Path (Portable, User-Agnostic) ---
static std::wstring GetAssetPath(const wchar_t* filename) {
    // 1. Standard Windhawk ProgramData shared directory
    wchar_t envProgramData[MAX_PATH] = {};
    if (GetEnvironmentVariableW(L"ProgramData", envProgramData, MAX_PATH)) {
        std::wstring p = std::wstring(envProgramData) + L"\\Windhawk\\Assets\\CMFBuds\\" + filename;
        if (GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES) return p;
    }

    // 2. Relative to current running module/DLL
    HMODULE hMod = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(GetAssetPath), &hMod)) {
        wchar_t modPath[MAX_PATH] = {};
        if (GetModuleFileNameW(hMod, modPath, MAX_PATH)) {
            wchar_t* pSlash = wcsrchr(modPath, L'\\');
            if (pSlash) {
                *pSlash = L'\0';
                std::wstring p1 = std::wstring(modPath) + L"\\Assets\\" + filename;
                if (GetFileAttributesW(p1.c_str()) != INVALID_FILE_ATTRIBUTES) return p1;

                std::wstring p2 = std::wstring(modPath) + L"\\..\\Assets\\" + filename;
                if (GetFileAttributesW(p2.c_str()) != INVALID_FILE_ATTRIBUTES) return p2;
            }
        }
    }

    // 3. User APPDATA
    wchar_t envAppData[MAX_PATH] = {};
    if (GetEnvironmentVariableW(L"APPDATA", envAppData, MAX_PATH)) {
        std::wstring p = std::wstring(envAppData) + L"\\Windhawk\\Assets\\CMFBuds\\" + filename;
        if (GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES) return p;
    }

    if (envProgramData[0] != L'\0') {
        return std::wstring(envProgramData) + L"\\Windhawk\\Assets\\CMFBuds\\" + filename;
    }
    return L"C:\\ProgramData\\Windhawk\\Assets\\CMFBuds\\" + std::wstring(filename);
}

// --- WIC Bitmap Loader for Direct2D (Anti-Aliased Downsampling, Never Locks Files) ---
static ID2D1Bitmap* LoadBitmapFromFile(ID2D1RenderTarget* pRT, IWICImagingFactory* pWIC, const wchar_t* path, UINT maxDim = 0) {
    if (!pRT || !pWIC || !path) return nullptr;

    FILE* f = _wfopen(path, L"rb");
    if (!f) return nullptr;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0 || sz > 16 * 1024 * 1024) {
        fclose(f);
        return nullptr;
    }

    std::vector<BYTE> buf(static_cast<size_t>(sz));
    size_t readBytes = fread(buf.data(), 1, static_cast<size_t>(sz), f);
    fclose(f);
    if (readBytes != static_cast<size_t>(sz)) return nullptr;

    IWICStream* pStream = nullptr;
    IWICBitmapDecoder* pDec = nullptr;
    IWICBitmapFrameDecode* pFrame = nullptr;
    IWICBitmapScaler* pScaler = nullptr;
    IWICFormatConverter* pConv = nullptr;
    ID2D1Bitmap* pBmp = nullptr;

    if (SUCCEEDED(pWIC->CreateStream(&pStream)) &&
        SUCCEEDED(pStream->InitializeFromMemory(buf.data(), static_cast<DWORD>(buf.size()))) &&
        SUCCEEDED(pWIC->CreateDecoderFromStream(pStream, nullptr, WICDecodeMetadataCacheOnLoad, &pDec)) &&
        SUCCEEDED(pDec->GetFrame(0, &pFrame))) {

        IWICBitmapSource* pSource = pFrame;
        UINT origW = 0, origH = 0;
        if (maxDim > 0 && SUCCEEDED(pFrame->GetSize(&origW, &origH)) && (origW > maxDim || origH > maxDim)) {
            float scale = static_cast<float>(maxDim) / static_cast<float>((std::max)(origW, origH));
            UINT targetW = (std::max)(1u, static_cast<UINT>(origW * scale + 0.5f));
            UINT targetH = (std::max)(1u, static_cast<UINT>(origH * scale + 0.5f));
            if (SUCCEEDED(pWIC->CreateBitmapScaler(&pScaler)) &&
                SUCCEEDED(pScaler->Initialize(pFrame, targetW, targetH, WICBitmapInterpolationModeFant))) {
                pSource = pScaler;
            }
        }

        if (SUCCEEDED(pWIC->CreateFormatConverter(&pConv)) &&
            SUCCEEDED(pConv->Initialize(pSource, GUID_WICPixelFormat32bppPBGRA,
                                        WICBitmapDitherTypeNone, nullptr, 0.0f, WICBitmapPaletteTypeCustom))) {
            pRT->CreateBitmapFromWicBitmap(pConv, nullptr, &pBmp);
        }
    }

    SafeRelease(pConv);
    SafeRelease(pScaler);
    SafeRelease(pFrame);
    SafeRelease(pDec);
    SafeRelease(pStream);
    return pBmp;
}

// --- CRC16 Modbus Utility ---
static unsigned short CalculateModbusCrc(const unsigned char* data, size_t length) {
    unsigned short crc = 0xFFFF;
    for (size_t i = 0; i < length; ++i) {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b) {
            crc = (crc & 1) ? static_cast<unsigned short>((crc >> 1) ^ 0xA001)
                            : static_cast<unsigned short>(crc >> 1);
        }
    }
    return crc;
}

// --- Parse MAC String to 6-byte Array ---
static bool ParseMacString(const std::wstring& macStr, unsigned char outMac[6]) {
    std::wstring clean;
    clean.reserve(12);
    for (wchar_t ch : macStr) {
        if (iswxdigit(ch)) {
            clean += towupper(ch);
        } else if (ch != L':' && ch != L'-' && !iswspace(ch)) {
            return false;
        }
    }
    if (clean.length() != 12) return false;
    for (int i = 0; i < 6; ++i) {
        wchar_t byteHex[3] = { clean[i * 2], clean[i * 2 + 1], 0 };
        outMac[i] = static_cast<unsigned char>(wcstoul(byteHex, nullptr, 16));
    }
    return true;
}

// --- Auto-Detect Paired CMF/Nothing Buds from Registry ---
// Improvement (v1.3.0): Uses RegEnumKeyExW, proper UTF-8 conversion for BTHPORT
// REG_BINARY device names, and returns empty instead of a hardcoded fallback MAC.
static std::wstring DetectPairedBudsMac(std::wstring& outFriendlyName) {
    HKEY hKey = nullptr;
    const wchar_t* subKey = L"SYSTEM\\CurrentControlSet\\Services\\BTHPORT\\Parameters\\Devices";
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, subKey, 0, KEY_READ, &hKey) != ERROR_SUCCESS) {
        return L"";
    }

    wchar_t nameBuf[256] = {};
    DWORD index = 0;
    std::wstring foundMac;

    for (;;) {
        DWORD nameLen = ARRAYSIZE(nameBuf);
        if (RegEnumKeyExW(hKey, index++, nameBuf, &nameLen, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) {
            break;
        }

        HKEY hDevKey = nullptr;
        if (RegOpenKeyExW(hKey, nameBuf, 0, KEY_READ, &hDevKey) != ERROR_SUCCESS) {
            continue;
        }

        unsigned char devNameBytes[512] = {};
        DWORD dataSize = sizeof(devNameBytes);
        DWORD type = 0;
        if (RegQueryValueExW(hDevKey, L"Name", nullptr, &type, devNameBytes, &dataSize) == ERROR_SUCCESS && dataSize > 0) {
            std::wstring devName;
            if (type == REG_SZ || type == REG_EXPAND_SZ) {
                size_t wlen = dataSize / sizeof(wchar_t);
                const wchar_t* wptr = reinterpret_cast<const wchar_t*>(devNameBytes);
                while (wlen > 0 && wptr[wlen - 1] == L'\0') --wlen;
                devName.assign(wptr, wlen);
            } else {
                devName = Utf8ToWide(reinterpret_cast<const char*>(devNameBytes), dataSize);
            }

            std::wstring lower = devName;
            for (auto& c : lower) c = towlower(c);

            if (lower.find(L"buds pro 2") != std::wstring::npos ||
                lower.find(L"cmf buds") != std::wstring::npos ||
                lower.find(L"nothing") != std::wstring::npos) {
                if (nameLen == 12) {
                    foundMac.clear();
                    foundMac.reserve(17);
                    for (size_t i = 0; i < 6; ++i) {
                        if (i > 0) foundMac += L":";
                        foundMac += towupper(nameBuf[i * 2]);
                        foundMac += towupper(nameBuf[i * 2 + 1]);
                    }
                    if (!devName.empty()) outFriendlyName = devName;
                    RegCloseKey(hDevKey);
                    break;
                }
            }
        }
        RegCloseKey(hDevKey);
    }

    RegCloseKey(hKey);
    return foundMac;
}

// --- Non-Blocking RFCOMM Send (Called Exclusively from Worker Thread) ---
// Improvement (v1.3.0): Handles partial writes and WSAEWOULDBLOCK within a 500 ms budget.
static bool SendRfcommPacket(SOCKET s, unsigned char& opId, unsigned short command,
                             const unsigned char* payload = nullptr, size_t payloadLen = 0) {
    if (s == INVALID_SOCKET || payloadLen > 512) return false;

    const size_t totalLen = 8 + payloadLen + 2;
    std::vector<unsigned char> pkt(totalLen);
    pkt[0] = 0x55;
    pkt[1] = 0x60;
    pkt[2] = 0x01;
    pkt[3] = static_cast<unsigned char>(command & 0xFF);
    pkt[4] = static_cast<unsigned char>((command >> 8) & 0xFF);
    pkt[5] = static_cast<unsigned char>(payloadLen & 0xFF);
    pkt[6] = static_cast<unsigned char>((payloadLen >> 8) & 0xFF);
    pkt[7] = ++opId;
    if (opId >= 250) opId = 1;

    if (payloadLen > 0 && payload != nullptr) {
        memcpy(&pkt[8], payload, payloadLen);
    }

    unsigned short crc = CalculateModbusCrc(pkt.data(), 8 + payloadLen);
    pkt[8 + payloadLen] = static_cast<unsigned char>(crc & 0xFF);
    pkt[8 + payloadLen + 1] = static_cast<unsigned char>((crc >> 8) & 0xFF);

    size_t sentTotal = 0;
    const ULONGLONG deadline = GetTickCount64() + 500;
    while (sentTotal < totalLen) {
        int sent = send(s, reinterpret_cast<const char*>(pkt.data() + sentTotal),
                        static_cast<int>(totalLen - sentTotal), 0);
        if (sent > 0) {
            sentTotal += static_cast<size_t>(sent);
            continue;
        }
        if (sent == SOCKET_ERROR && WSAGetLastError() == WSAEWOULDBLOCK) {
            if (WaitForSingleObject(g_stopEvent, 0) == WAIT_OBJECT_0) return false;
            ULONGLONG now = GetTickCount64();
            if (now >= deadline) return false;
            fd_set writeSet;
            FD_ZERO(&writeSet);
            FD_SET(s, &writeSet);
            ULONGLONG remMs = deadline - now;
            timeval tv = { static_cast<long>(remMs / 1000), static_cast<long>((remMs % 1000) * 1000) };
            int sel = select(0, nullptr, &writeSet, nullptr, &tv);
            if (sel <= 0) return false;
            continue;
        }
        return false;
    }
    return true;
}

static bool ParseBatteryFrame(const unsigned char* p, size_t len) {
    if (len < 1) return false;
    int count = p[0];
    bool hasL = false, hasR = false, hasC = false;
    int l = -1, r = -1, c = -1;
    bool cl = false, cr = false, cc = false;

    for (int i = 0; i < count; ++i) {
        size_t o = 1 + static_cast<size_t>(i) * 2;
        if (o + 1 >= len) break;
        unsigned char id = p[o];
        unsigned char v = p[o + 1];
        int lvl = v & 0x7F;
        bool chg = (v & 0x80) != 0;

        // Values > 100 (e.g., 0x7F / 127) mean absent/unknown; clear instead of rendering 127%.
        switch (id) {
            case 0x02:
                hasL = true;
                if (lvl <= 100) { l = lvl; cl = chg; } else { l = -1; cl = false; }
                break;
            case 0x03:
                hasR = true;
                if (lvl <= 100) { r = lvl; cr = chg; } else { r = -1; cr = false; }
                break;
            case 0x04:
                hasC = true;
                if (lvl <= 100) { c = lvl; cc = chg; } else { c = -1; cc = false; }
                break;
        }
    }

    bool changed = false;
    bool saveCaseToStore = false;
    int savedCasePct = -1;
    time_t savedCaseTime = 0;
    {
        SrwExclusiveGuard lock(g_stateLock);
        time_t now = time(nullptr);
        if (hasL && (g_state.batteryLeft != l || g_state.chargingLeft != cl)) {
            g_state.batteryLeft = l;
            g_state.chargingLeft = cl;
            changed = true;
        }
        if (hasR && (g_state.batteryRight != r || g_state.chargingRight != cr)) {
            g_state.batteryRight = r;
            g_state.chargingRight = cr;
            changed = true;
        }
        if (hasC) {
            if (c >= 0) {
                if (g_state.batteryCase != c || g_state.chargingCase != cc || !g_state.caseIsLive) {
                    g_state.batteryCase = c;
                    g_state.chargingCase = cc;
                    g_state.caseIsLive = true;
                    changed = true;
                }
                bool pctChanged = (g_state.lastKnownCaseBattery != c);
                bool timeStale = (g_state.lastKnownCaseUpdated == 0 || (now - g_state.lastKnownCaseUpdated) >= 60);
                g_state.lastKnownCaseBattery = c;
                g_state.lastKnownCaseUpdated = now;
                if (pctChanged || timeStale) {
                    saveCaseToStore = true;
                    savedCasePct = c;
                    savedCaseTime = now;
                }
            } else {
                // Case lid closed / sleeping: drop live flag but retain lastKnownCaseBattery + timestamp
                if (g_state.caseIsLive || g_state.batteryCase != -1 || g_state.chargingCase) {
                    g_state.batteryCase = -1;
                    g_state.chargingCase = false;
                    g_state.caseIsLive = false;
                    changed = true;
                }
            }
        }
        bool newHasData = (g_state.batteryLeft >= 0 || g_state.batteryRight >= 0);
        if (g_state.hasData != newHasData) {
            g_state.hasData = newHasData;
            changed = true;
        }
        g_state.lastUpdated = now;
    }

    if (saveCaseToStore) {
        SaveLastKnownCaseBattery(savedCasePct, savedCaseTime);
    }

    // Only wake the UI thread when visible state actually changed.
    if (changed) {
        WriteDebugLog(L"ParseBatteryFrame: updated L=%d(%d) R=%d(%d) C=%d(%d)",
                      l, static_cast<int>(cl), r, static_cast<int>(cr), c, static_cast<int>(cc));
        PostDataUpdated();
    }
    return (hasC && c >= 0);
}

static void ParseAncFrame(unsigned short cmd, const unsigned char* p, size_t len) {
    if (len < 1) return;

    // Fix (v1.4.4): CMF/Nothing 0x401E and 0xE003 payloads carry 3-byte TLV records:
    //   [type, value, 0x00] where type 0x01 holds the active ANC mode byte.
    // Example: [01 07 00 02 01 00] (Transparency) or [01 05 00 02 01 00] (Off).
    // Reading fixed p[4] always grabbed 0x01 from the second record and snapped the dot back to ANC!
    // Scanning 3-byte records for type==0x01 supports [01 mode 00 02 01 00], [01 mode 00], and [02 01 00 01 mode 00].
    bool found = false;
    unsigned char raw = 0;
    for (size_t i = 0; i + 2 < len; i += 3) {
        if (p[i] == 0x01) {
            raw = p[i + 1];
            found = true;
            break;
        }
    }
    if (!found) {
        if (len == 2) { raw = p[1]; found = true; }
        else if (len == 1) { raw = p[0]; found = true; }
    }

    int mode = 0;
    if (found) {
        if (raw == 0x05) mode = 3;                     // Off
        else if (raw == 0x07) mode = 2;                // Transparency
        else if (raw >= 0x01 && raw <= 0x04) mode = 1; // ANC (High/Mid/Low/Adaptive)
    }

    if (g_enableDebugLog.load(std::memory_order_relaxed)) {
        wchar_t hexBuf[128] = {};
        size_t pos = 0;
        for (size_t i = 0; i < len && i < 24 && pos + 4 < ARRAYSIZE(hexBuf); ++i) {
            pos += static_cast<size_t>(swprintf_s(hexBuf + pos, ARRAYSIZE(hexBuf) - pos, L"%02X ", p[i]));
        }
        WriteDebugLog(L"ParseAncFrame: cmd=0x%04X len=%zu bytes=[%ls] found=%d raw=0x%02X -> mode=%d",
                      cmd, len, hexBuf, static_cast<int>(found), static_cast<unsigned int>(raw), mode);
    }

    if (mode == 0) return; // Ignore unrecognized bytes instead of forcing a fallback mode

    bool changed = false;
    {
        SrwExclusiveGuard lock(g_stateLock);
        if (g_state.ancMode != mode) {
            g_state.ancMode = mode;
            changed = true;
        }
    }

    if (changed) {
        PostDataUpdated();
    }
}

static bool WaitStopOrWake(DWORD ms) {
    HANDLE handles[2] = { g_stopEvent, g_wakeEvent };
    DWORD r = WaitForMultipleObjects(2, handles, FALSE, ms);
    return (r == WAIT_OBJECT_0);
}

static void SetDisconnectedStateAndNotify() {
    bool wasConnected = false;
    {
        SrwExclusiveGuard lock(g_stateLock);
        wasConnected = g_state.connected || g_state.hasData;
        ResetConnectionStateLocked(g_state);
    }
    if (wasConnected) {
        WriteDebugLog(L"BluetoothWorkerProc: DISCONNECTED, state cleared");
        PostDataUpdated();
    }
}

// --- Event-Driven Bluetooth RFCOMM Worker Thread ---
// Improvement (v1.3.0): Uses WSAEventSelect + WSAWaitForMultipleEvents for ~0% idle
// CPU, instant FD_CLOSE/stop/wake handling, OS ACL link checks, and heartbeat timeouts.
static void BluetoothWorkerProc() {
    static const DWORD LINK_CHECK_INTERVAL_MS = 2000;
    static const DWORD POLL_REPLY_TIMEOUT_MS = 5000;

    WriteDebugLog(L"BluetoothWorkerProc: started");
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        WriteDebugLog(L"BluetoothWorkerProc: WSAStartup failed");
        return;
    }

    HMODULE hBthProps = LoadLibraryW(L"bthprops.cpl");
    pfnBluetoothGetDeviceInfo pGetDevInfo = hBthProps
        ? reinterpret_cast<pfnBluetoothGetDeviceInfo>(GetProcAddress(hBthProps, "BluetoothGetDeviceInfo"))
        : nullptr;
    WriteDebugLog(L"BluetoothWorkerProc: BluetoothGetDeviceInfo=%p", pGetDevInfo);

    uint64_t cachedSettingsVersion = 0;
    std::wstring cachedMac;
    std::wstring cachedFriendlyName = L"CMF Buds Pro 2";
    unsigned char opId = 1;

    while (WaitForSingleObject(g_stopEvent, 0) == WAIT_TIMEOUT) {
        uint64_t curVersion = g_btSettingsVersion.load(std::memory_order_acquire);
        std::wstring configuredMac;
        int pollInterval = 30;
        {
            SrwSharedGuard lock(g_settingsLock);
            configuredMac = g_settings.deviceMac;
            pollInterval = (g_settings.pollIntervalSec >= 5) ? g_settings.pollIntervalSec : 30;
        }

        if (curVersion != cachedSettingsVersion) {
            cachedSettingsVersion = curVersion;
            cachedMac.clear();
            cachedFriendlyName = L"CMF Buds Pro 2";
        }

        const bool isAuto = configuredMac.empty() || _wcsicmp(configuredMac.c_str(), L"auto") == 0;
        if (isAuto) {
            if (cachedMac.empty()) {
                cachedMac = DetectPairedBudsMac(cachedFriendlyName);
            }
        } else {
            cachedMac = configuredMac;
        }

        unsigned char macBytes[6] = {};
        if (cachedMac.empty() || !ParseMacString(cachedMac, macBytes)) {
            SetDisconnectedStateAndNotify();
            if (WaitStopOrWake(5000)) break;
            g_forceSyncRequested.store(false, std::memory_order_release);
            continue;
        }

        // Fast kernel link-state check: avoid RFCOMM connect() when buds are disconnected
        const bool manualRetry = g_forceSyncRequested.exchange(false, std::memory_order_acq_rel);
        BtLinkState linkState = QueryBtLinkState(pGetDevInfo, macBytes);
        if (linkState == BtLinkState::Disconnected && !manualRetry) {
            SetDisconnectedStateAndNotify();
            if (isAuto) {
                cachedMac.clear(); // Allow picking up newly paired CMF/Nothing buds
            }
            if (WaitStopOrWake(LINK_CHECK_INTERVAL_MS)) break;
            continue;
        }

        WriteDebugLog(L"BluetoothWorkerProc: connecting to %ls (%ls)", cachedMac.c_str(), cachedFriendlyName.c_str());

        SOCKET s = socket(32 /*AF_BTH*/, SOCK_STREAM, 3 /*BTHPROTO_RFCOMM*/);
        if (s == INVALID_SOCKET) {
            SetDisconnectedStateAndNotify();
            if (WaitStopOrWake(3000)) break;
            continue;
        }

        WSAEVENT hSockEvent = WSACreateEvent();
        if (hSockEvent == WSA_INVALID_EVENT ||
            WSAEventSelect(s, hSockEvent, FD_CONNECT | FD_READ | FD_CLOSE) == SOCKET_ERROR) {
            if (hSockEvent != WSA_INVALID_EVENT) WSACloseEvent(hSockEvent);
            closesocket(s);
            SetDisconnectedStateAndNotify();
            if (WaitStopOrWake(3000)) break;
            continue;
        }

        unsigned char sa[30] = {};
        sa[0] = 32; // AF_BTH
        for (int i = 0; i < 6; ++i) sa[2 + i] = macBytes[5 - i];
        // Nothing/CMF control service UUID; port stays 0 so Windows resolves the RFCOMM channel
        const GUID svc = { 0xaeac4a03, 0xdff5, 0x498f, { 0x84, 0x3a, 0x34, 0x48, 0x7c, 0xf1, 0x33, 0xeb } };
        memcpy(sa + 10, &svc, sizeof(svc));

        bool connected = false;
        int lastErr = 0;
        int rc = connect(s, reinterpret_cast<const sockaddr*>(sa), sizeof(sa));
        if (rc == 0) {
            connected = true;
        } else {
            int err = WSAGetLastError();
            if (err == WSAEWOULDBLOCK) {
                const ULONGLONG connectDeadline = GetTickCount64() + 10000;
                HANDLE connHandles[2] = { g_stopEvent, hSockEvent };
                for (;;) {
                    ULONGLONG now = GetTickCount64();
                    if (now >= connectDeadline) {
                        lastErr = WSAETIMEDOUT;
                        break;
                    }
                    DWORD waitMs = static_cast<DWORD>(connectDeadline - now);
                    DWORD wr = WSAWaitForMultipleEvents(2, connHandles, FALSE, waitMs, FALSE);
                    if (wr == WSA_WAIT_EVENT_0) {
                        lastErr = WSAEINTR;
                        break;
                    } else if (wr == WSA_WAIT_EVENT_0 + 1) {
                        WSANETWORKEVENTS ne = {};
                        if (WSAEnumNetworkEvents(s, hSockEvent, &ne) == SOCKET_ERROR) {
                            lastErr = WSAGetLastError();
                            break;
                        }
                        if (ne.lNetworkEvents & FD_CONNECT) {
                            if (ne.iErrorCode[FD_CONNECT_BIT] == 0) {
                                connected = true;
                            } else {
                                lastErr = ne.iErrorCode[FD_CONNECT_BIT];
                            }
                            break;
                        }
                        if (ne.lNetworkEvents & FD_CLOSE) {
                            lastErr = ne.iErrorCode[FD_CLOSE_BIT];
                            break;
                        }
                    } else {
                        lastErr = WSAETIMEDOUT;
                        break;
                    }
                }
            } else {
                lastErr = err;
            }
        }

        if (!connected) {
            WSACloseEvent(hSockEvent);
            closesocket(s);
            if (WaitForSingleObject(g_stopEvent, 0) == WAIT_OBJECT_0) break;
            WriteDebugLog(L"BluetoothWorkerProc: connect failed to %ls, err=%d", cachedMac.c_str(), lastErr);
            SetDisconnectedStateAndNotify();
            if (WaitStopOrWake(3500)) break;
            continue;
        }

        WriteDebugLog(L"BluetoothWorkerProc: CONNECTED to %ls", cachedMac.c_str());

        {
            SrwExclusiveGuard lock(g_stateLock);
            ResetConnectionStateLocked(g_state);
            g_state.connected = true;
            g_state.deviceMac = cachedMac;
            g_state.deviceName = cachedFriendlyName;
        }

        const std::wstring activeConfiguredMac = configuredMac;
        ULONGLONG now = GetTickCount64();
        ULONGLONG lastLinkCheckTime = now;
        ULONGLONG lastPollTime = now;
        ULONGLONG pollSentTime = now;
        ULONGLONG pendingAncReadAt = now + 100; // Non-blocking delay before initial 0xC01E query
        // Improvement (v1.4.3): One quick follow-up battery query if the very first reply
        // after opening the case omitted 0x04 while the case MCU was waking up.
        ULONGLONG pendingCaseRetryAt = now + 1500;
        bool gotLiveCaseThisSession = false;
        bool awaitingPollReply = true;
        int pollRetryCount = 0;

        bool linkAlive = SendRfcommPacket(s, opId, 0xC007); // Cmd.Battery

        std::vector<unsigned char> rxBuf;
        rxBuf.reserve(256);
        unsigned char tempBuf[1024];

        HANDLE loopHandles[3] = { g_stopEvent, g_wakeEvent, hSockEvent };
        while (linkAlive) {
            now = GetTickCount64();
            DWORD waitMs = LINK_CHECK_INTERVAL_MS;
            auto clampWait = [&](ULONGLONG deadline) {
                ULONGLONG d = (deadline > now) ? (deadline - now) : 0;
                if (d < waitMs) waitMs = static_cast<DWORD>(d);
            };
            clampWait(lastLinkCheckTime + LINK_CHECK_INTERVAL_MS);
            clampWait(lastPollTime + static_cast<ULONGLONG>(pollInterval) * 1000ULL);
            if (pendingAncReadAt != 0) clampWait(pendingAncReadAt);
            if (pendingCaseRetryAt != 0) clampWait(pendingCaseRetryAt);
            if (awaitingPollReply) clampWait(pollSentTime + POLL_REPLY_TIMEOUT_MS);

            DWORD wr = WSAWaitForMultipleEvents(3, loopHandles, FALSE, waitMs, FALSE);
            if (wr == WSA_WAIT_EVENT_0) {
                linkAlive = false;
                break;
            }

            now = GetTickCount64();

            // Apply updated pollInterval live; reconnect immediately if target MAC changed
            uint64_t latestVer = g_btSettingsVersion.load(std::memory_order_acquire);
            if (latestVer != cachedSettingsVersion) {
                std::wstring newMac;
                int newPoll = 30;
                {
                    SrwSharedGuard lock(g_settingsLock);
                    newMac = g_settings.deviceMac;
                    newPoll = (g_settings.pollIntervalSec >= 5) ? g_settings.pollIntervalSec : 30;
                }
                if (_wcsicmp(newMac.c_str(), activeConfiguredMac.c_str()) != 0) {
                    WriteDebugLog(L"BluetoothWorkerProc: target MAC changed, reconnecting");
                    break;
                }
                cachedSettingsVersion = latestVer;
                pollInterval = newPoll;
            }

            if (wr == WSA_WAIT_EVENT_0 + 1) {
                // Pending ANC switch requested from UI thread
                int ancTarget = g_pendingAncMode.exchange(0, std::memory_order_acq_rel);
                if (ancTarget >= 1 && ancTarget <= 3) {
                    unsigned char wireVal = (ancTarget == 3) ? 0x05 : (ancTarget == 2) ? 0x07 : 0x01;
                    unsigned char payload[3] = { 0x01, wireVal, 0x00 };
                    if (!SendRfcommPacket(s, opId, 0xF00F, payload, sizeof(payload))) {
                        break;
                    }
                    WriteDebugLog(L"Sent ANC switch packet: wireVal=0x%02X, targetMode=%d",
                                  static_cast<unsigned int>(wireVal), ancTarget);
                    pendingAncReadAt = now + 300; // Wait for earbuds firmware to finish switching before reading back
                }

                // Manual force sync requested from UI thread
                if (g_forceSyncRequested.exchange(false, std::memory_order_acq_rel)) {
                    if (!SendRfcommPacket(s, opId, 0xC007)) break;
                    lastPollTime = now;
                    pollSentTime = now;
                    awaitingPollReply = true;
                    pollRetryCount = 0;
                    pendingAncReadAt = now + 60;
                }
            } else if (wr == WSA_WAIT_EVENT_0 + 2) {
                WSANETWORKEVENTS ne = {};
                if (WSAEnumNetworkEvents(s, hSockEvent, &ne) == SOCKET_ERROR) {
                    break;
                }

                if (ne.lNetworkEvents & FD_READ) {
                    for (;;) {
                        int n = recv(s, reinterpret_cast<char*>(tempBuf), sizeof(tempBuf), 0);
                        if (n > 0) {
                            rxBuf.insert(rxBuf.end(), tempBuf, tempBuf + n);
                            size_t offset = 0;
                            // Cursor-based parsing + magic header, length bound, and CRC-16/MODBUS validation
                            while (offset + 10 <= rxBuf.size()) {
                                const unsigned char* frame = rxBuf.data() + offset;
                                if (frame[0] != 0x55 || frame[1] != 0x60) {
                                    ++offset;
                                    continue;
                                }
                                size_t pLen = static_cast<size_t>(frame[5]) | (static_cast<size_t>(frame[6]) << 8);
                                if (pLen > 512) {
                                    ++offset;
                                    continue;
                                }
                                size_t frameLen = 8 + pLen + 2;
                                if (offset + frameLen > rxBuf.size()) {
                                    break;
                                }

                                unsigned short expectedCrc = static_cast<unsigned short>(
                                    frame[8 + pLen] | (frame[9 + pLen] << 8));
                                unsigned short actualCrc = CalculateModbusCrc(frame, 8 + pLen);
                                if (actualCrc != expectedCrc) {
                                    WriteDebugLog(L"CRC mismatch: got=0x%04X expected=0x%04X, resyncing",
                                                  actualCrc, expectedCrc);
                                    ++offset;
                                    continue;
                                }

                                unsigned short cmd = static_cast<unsigned short>(frame[3] | (frame[4] << 8));
                                const unsigned char* payload = frame + 8;

                                if (cmd == 0x4007 || cmd == 0xE001) {
                                    awaitingPollReply = false;
                                    pollRetryCount = 0;
                                    if (ParseBatteryFrame(payload, pLen)) {
                                        gotLiveCaseThisSession = true;
                                        pendingCaseRetryAt = 0;
                                    }
                                } else if (cmd == 0x401E || cmd == 0xE003) {
                                    ParseAncFrame(cmd, payload, pLen);
                                }

                                offset += frameLen;
                            }

                            if (offset > 0) {
                                rxBuf.erase(rxBuf.begin(), rxBuf.begin() + static_cast<ptrdiff_t>(offset));
                            }
                            if (rxBuf.size() > 4096) {
                                rxBuf.clear();
                            }
                        } else if (n == 0) {
                            linkAlive = false;
                            break;
                        } else {
                            int err = WSAGetLastError();
                            if (err != WSAEWOULDBLOCK) {
                                linkAlive = false;
                            }
                            break;
                        }
                    }
                }

                if (ne.lNetworkEvents & FD_CLOSE) {
                    linkAlive = false;
                }
            }

            if (!linkAlive) break;

            // Periodic OS ACL link-state check (catches silent disconnect / closed case lid quickly)
            if (now - lastLinkCheckTime >= LINK_CHECK_INTERVAL_MS) {
                lastLinkCheckTime = now;
                if (QueryBtLinkState(pGetDevInfo, macBytes) == BtLinkState::Disconnected) {
                    WriteDebugLog(L"BluetoothWorkerProc: OS reports device disconnected");
                    break;
                }
            }

            if (pendingAncReadAt != 0 && now >= pendingAncReadAt) {
                pendingAncReadAt = 0;
                if (!SendRfcommPacket(s, opId, 0xC01E)) break;
            }

            // One-shot follow-up query shortly after connect if case battery wasn't in the first frame
            if (pendingCaseRetryAt != 0 && now >= pendingCaseRetryAt) {
                pendingCaseRetryAt = 0;
                if (!gotLiveCaseThisSession) {
                    if (!SendRfcommPacket(s, opId, 0xC007)) break;
                    lastPollTime = now;
                    pollSentTime = now;
                    awaitingPollReply = true;
                }
            }

            // Heartbeat timeout fallback (1 retry, then treat as disconnected)
            if (awaitingPollReply && (now - pollSentTime >= POLL_REPLY_TIMEOUT_MS)) {
                if (pollRetryCount == 0) {
                    pollRetryCount = 1;
                    pollSentTime = now;
                    if (!SendRfcommPacket(s, opId, 0xC007)) break;
                } else {
                    WriteDebugLog(L"BluetoothWorkerProc: heartbeat timed out, closing link");
                    break;
                }
            }

            // Scheduled background poll
            if (now - lastPollTime >= static_cast<ULONGLONG>(pollInterval) * 1000ULL) {
                if (!SendRfcommPacket(s, opId, 0xC007)) break;
                lastPollTime = now;
                pollSentTime = now;
                awaitingPollReply = true;
                pollRetryCount = 0;
                pendingAncReadAt = now + 60;
            }
        }

        WSACloseEvent(hSockEvent);
        closesocket(s);
        SetDisconnectedStateAndNotify();

        if (WaitStopOrWake(2500)) break;
    }

    if (hBthProps) FreeLibrary(hBthProps);
    WSACleanup();
    WriteDebugLog(L"BluetoothWorkerProc: exited");
}

// Returns true when the auto-hide taskbar is slid off the edge (only <=6px sliver left).
static bool IsTaskbarSlidOffEdge(const RECT& rcTb, const RECT& rcMon) {
    const int tbW = rcTb.right - rcTb.left;
    const int tbH = rcTb.bottom - rcTb.top;
    if (tbW <= 0 || tbH <= 0) return true;
    const int visW = (std::min)(rcTb.right, rcMon.right) - (std::max)(rcTb.left, rcMon.left);
    const int visH = (std::min)(rcTb.bottom, rcMon.bottom) - (std::max)(rcTb.top, rcMon.top);
    return (visW <= 6 || visH <= 6);
}

static bool IsTaskbarAutoHideEnabled(HWND hTaskbar) {
    APPBARDATA abd = {};
    abd.cbSize = sizeof(abd);
    abd.hWnd = hTaskbar;
    return (SHAppBarMessage(ABM_GETSTATE, &abd) & ABS_AUTOHIDE) != 0;
}

// --- Fullscreen & Visibility Helpers ---
static bool IsFullScreenBlockingTaskbar(HWND hTaskbar) {
    HWND fg = GetForegroundWindow();
    if (!fg) return false;
    if (fg == GetDesktopWindow() || fg == GetShellWindow()) return false;
    if (fg == g_hTaskbarPillWnd || fg == g_hFlyoutWnd || fg == g_hTrayWnd.load(std::memory_order_relaxed)) return false;

    if (hTaskbar && (fg == hTaskbar || IsChild(hTaskbar, fg))) return false;
    if (!IsWindowVisible(fg) || IsIconic(fg)) return false;

    // Fix (v1.4.4): When taskbar auto-hide is ON, rcWork == rcMonitor, so every maximized
    // window overlaps rcMonitor and falsely looked "fullscreen" until clicking the taskbar.
    if (IsZoomed(fg)) return false;

    wchar_t cls[64] = {};
    GetClassNameW(fg, cls, ARRAYSIZE(cls));
    if (wcscmp(cls, L"Shell_TrayWnd") == 0 ||
        wcscmp(cls, L"Shell_SecondaryTrayWnd") == 0 ||
        wcscmp(cls, L"Windows.UI.Core.CoreWindow") == 0 ||
        wcscmp(cls, L"Progman") == 0 ||
        wcscmp(cls, L"WorkerW") == 0 ||
        wcscmp(cls, L"XamlExplorerHostIslandWindow") == 0 ||
        wcscmp(cls, L"Windows.UI.Composition.DesktopWindowContentBridge") == 0 ||
        wcscmp(cls, L"NotifyIconOverflowWindow") == 0) {
        return false;
    }

    // If auto-hide is ON and the taskbar itself is visibly raised, always rise with it
    if (hTaskbar && IsTaskbarAutoHideEnabled(hTaskbar)) {
        RECT rcTb = {};
        HMONITOR hPrimary = MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY);
        MONITORINFO miP = { sizeof(miP) };
        if (GetWindowRect(hTaskbar, &rcTb) && GetMonitorInfoW(hPrimary, &miP) &&
            !IsTaskbarSlidOffEdge(rcTb, miP.rcMonitor)) {
            return false;
        }
    }

    HMONITOR mon = MonitorFromWindow(hTaskbar ? hTaskbar : fg, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = { sizeof(mi) };
    if (!GetMonitorInfoW(mon, &mi)) return false;

    RECT fgRect = {};
    if (!GetWindowRect(fg, &fgRect)) return false;

    return (fgRect.left <= mi.rcMonitor.left &&
            fgRect.top <= mi.rcMonitor.top &&
            fgRect.right >= mi.rcMonitor.right &&
            fgRect.bottom >= mi.rcMonitor.bottom);
}

// Improvement (v1.3.0): Centralized connected-only visibility gate.
// Now properly honors showTaskbarPill as well as hideWhenDisconnected.
static bool ShouldRunTaskbarTimer(const ModSettings& settings, const BudsBatteryState& state) {
    if (!settings.showTaskbarPill) return false;
    if (settings.hideWhenDisconnected && (!state.connected || !state.hasData)) return false;
    return true;
}

static bool ShouldShowTaskbarPill(const ModSettings& settings, const BudsBatteryState& state,
                                  HWND hTaskbar, bool* outFullscreen = nullptr) {
    if (outFullscreen) *outFullscreen = false;
    if (!ShouldRunTaskbarTimer(settings, state)) return false;
    if (!hTaskbar || !IsWindow(hTaskbar) || !IsWindowVisible(hTaskbar)) return false;
    bool fs = IsFullScreenBlockingTaskbar(hTaskbar);
    if (outFullscreen) *outFullscreen = fs;
    return !fs;
}

static bool PtInWindowRect(HWND hWnd, const POINT& pt) {
    if (!hWnd || !IsWindow(hWnd) || !IsWindowVisible(hWnd)) return false;
    RECT rc = {};
    return GetWindowRect(hWnd, &rc) && PtInRect(&rc, pt);
}

static void StartFlyoutHoverTimer() {
    HWND hTray = g_hTrayWnd.load(std::memory_order_relaxed);
    if (!hTray || !IsWindow(hTray)) return;
    g_flyoutCursorLeftAt = 0;
    if (!g_flyoutHoverTimerActive) {
        SetTimer(hTray, IDT_FLYOUT_HOVER_TIMER, 100, nullptr);
        g_flyoutHoverTimerActive = true;
    }
}

static void CloseFlyout() {
    HWND hTray = g_hTrayWnd.load(std::memory_order_relaxed);
    if (g_flyoutHoverTimerActive && hTray && IsWindow(hTray)) {
        KillTimer(hTray, IDT_FLYOUT_HOVER_TIMER);
    }
    g_flyoutHoverTimerActive = false;
    g_flyoutCursorLeftAt = 0;

    if (g_hFlyoutWnd && IsWindow(g_hFlyoutWnd) && IsWindowVisible(g_hFlyoutWnd)) {
        ShowWindow(g_hFlyoutWnd, SW_HIDE);
    }
    g_flyoutHoveredBtn = 0;
    g_flyoutPressedBtn = 0;
}

static void StopTaskbarAnimBurstTimer() {
    HWND hTray = g_hTrayWnd.load(std::memory_order_relaxed);
    if (g_animTimerActive && hTray && IsWindow(hTray)) {
        KillTimer(hTray, IDT_TASKBAR_SYNC_TIMER);
    }
    g_animTimerActive = false;
    g_tbStableTicks = 0;
}

static void StartTaskbarAnimBurstTimer() {
    HWND hTray = g_hTrayWnd.load(std::memory_order_relaxed);
    if (!hTray || !IsWindow(hTray)) return;
    g_tbStableTicks = 0;
    if (!g_animTimerActive) {
        SetTimer(hTray, IDT_TASKBAR_SYNC_TIMER, 16, nullptr);
        g_animTimerActive = true;
    }
}

static void UnhookTaskbarHooks() {
    if (g_hTaskbarLocHook) {
        UnhookWinEvent(g_hTaskbarLocHook);
        g_hTaskbarLocHook = nullptr;
    }
    if (g_hTaskbarVisHook) {
        UnhookWinEvent(g_hTaskbarVisHook);
        g_hTaskbarVisHook = nullptr;
    }
    g_hHookedTaskbar = nullptr;
    StopTaskbarAnimBurstTimer();
}

// Improvement (v1.4.0): Scoped WinEvent hooks on Shell_TrayWnd's thread fire instantly
// when the taskbar slides up/down, shows, or hides — 0% CPU when the taskbar is idle.
static void CALLBACK TaskbarWinEventProc(HWINEVENTHOOK, DWORD event, HWND hwnd,
                                         LONG idObject, LONG idChild, DWORD, DWORD) {
    if (idObject != OBJID_WINDOW || idChild != CHILDID_SELF) return;
    if (!hwnd || hwnd != g_hHookedTaskbar) return;

    if (event == EVENT_OBJECT_HIDE) {
        // Improvement (v1.4.1): Hide only the pill when the taskbar hides; let the flyout close via cursor-leave delay.
        HidePill(false);
        StopTaskbarAnimBurstTimer();
        return;
    }

    if (event == EVENT_OBJECT_LOCATIONCHANGE || event == EVENT_OBJECT_SHOW) {
        if (g_hTaskbarPillWnd && IsWindow(g_hTaskbarPillWnd)) {
            PositionTaskbarPill(g_hTaskbarPillWnd, false, false);
            StartTaskbarAnimBurstTimer();
        }
    }
}

static void EnsureTaskbarHooks(HWND hTaskbar) {
    if (!hTaskbar || !IsWindow(hTaskbar)) {
        UnhookTaskbarHooks();
        return;
    }
    if (hTaskbar == g_hHookedTaskbar && g_hTaskbarLocHook && g_hTaskbarVisHook) {
        return;
    }

    UnhookTaskbarHooks();

    DWORD tbPid = 0;
    DWORD tbTid = GetWindowThreadProcessId(hTaskbar, &tbPid);
    if (tbPid == 0 || tbTid == 0) return;

    const DWORD flags = WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNTHREAD;
    g_hTaskbarLocHook = SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_LOCATIONCHANGE,
                                        nullptr, TaskbarWinEventProc, tbPid, tbTid, flags);
    g_hTaskbarVisHook = SetWinEventHook(EVENT_OBJECT_SHOW, EVENT_OBJECT_HIDE,
                                        nullptr, TaskbarWinEventProc, tbPid, tbTid, flags);
    g_hHookedTaskbar = hTaskbar;
    WriteDebugLog(L"EnsureTaskbarHooks: hooked Shell_TrayWnd=%p (pid=%lu tid=%lu) loc=%p vis=%p",
                  hTaskbar, tbPid, tbTid, g_hTaskbarLocHook, g_hTaskbarVisHook);
}

// Stops the 1s UI tick timer and taskbar hooks while offline/disabled for zero idle wakeups.
static void SyncTaskbarTimer(HWND hTray, const ModSettings& settings, const BudsBatteryState& state) {
    if (!hTray || !IsWindow(hTray)) return;
    bool needTimer = ShouldRunTaskbarTimer(settings, state);
    if (needTimer) {
        if (!g_tickTimerActive) {
            SetTimer(hTray, IDT_UI_TICK_TIMER, 1000, nullptr);
            g_tickTimerActive = true;
        }
        HWND hTaskbar = FindWindowW(L"Shell_TrayWnd", nullptr);
        EnsureTaskbarHooks(hTaskbar);
    } else {
        if (g_tickTimerActive) {
            KillTimer(hTray, IDT_UI_TICK_TIMER);
            g_tickTimerActive = false;
        }
        UnhookTaskbarHooks();
    }
}

static void HidePill(bool hideFlyout) {
    if (g_hTaskbarPillWnd && IsWindow(g_hTaskbarPillWnd) && IsWindowVisible(g_hTaskbarPillWnd)) {
        ShowWindow(g_hTaskbarPillWnd, SW_HIDE);
    }
    g_pillHovered = false;
    g_pillPlace.valid = false;
    g_pillPlace.visX = -9999;
    g_pillPlace.visY = -9999;
    g_pillPlace.visW = 0;
    g_pillPlace.visH = 0;

    if (hideFlyout) {
        CloseFlyout();
    }
}



// Walk upward from hWnd; only re-assert HWND_TOPMOST if Shell_TrayWnd rose above it.
static bool IsTaskbarAboveWindow(HWND hWnd, HWND hTaskbar) {
    HWND cur = GetWindow(hWnd, GW_HWNDPREV);
    for (int i = 0; i < 64 && cur; ++i) {
        if (cur == hTaskbar) return true;
        cur = GetWindow(cur, GW_HWNDPREV);
    }
    return false;
}

// --- Pill Geometry Helpers (single source of truth for width & layout) ---
static float CalcPillItemWidthDip(bool charging) {
    return 20.0f + 4.0f + (charging ? 52.0f : 40.0f);
}

static float CalcPillWidthDip(const BudsBatteryState& state) {
    // Taskbar pill intentionally shows only Left and Right earbuds; case battery is shown in the flyout.
    return 8.0f + CalcPillItemWidthDip(state.chargingLeft) + CalcPillItemWidthDip(state.chargingRight) + 6.0f;
}

// --- Position and Sync Pill Seamlessly with Taskbar (Supports Auto-Hide Slide) ---
static void PositionTaskbarPill(HWND hWnd, bool forceRender, bool refreshWidgets) {
    if (!hWnd || !IsWindow(hWnd)) return;

    static bool s_inPositioning = false;
    if (s_inPositioning) return;
    s_inPositioning = true;
    struct ReentrancyReset {
        bool& flag;
        ~ReentrancyReset() { flag = false; }
    } resetGuard{ s_inPositioning };

    // Take consistent locked snapshots (fixes previous unlocked g_state.batteryCase read)
    ModSettings settings;
    {
        SrwSharedGuard lock(g_settingsLock);
        settings = g_settings;
    }
    BudsBatteryState state;
    {
        SrwSharedGuard lock(g_stateLock);
        state = g_state;
    }

    HWND hTaskbar = FindWindowW(L"Shell_TrayWnd", nullptr);
    bool fs = false;
    if (!ShouldShowTaskbarPill(settings, state, hTaskbar, &fs)) {
        HidePill(true);
        return;
    }

    // Keep WinEvent hooks bound to the active Shell_TrayWnd (handles Explorer restarts)
    EnsureTaskbarHooks(hTaskbar);

    RECT rcTaskbar = {};
    if (!GetWindowRect(hTaskbar, &rcTaskbar)) {
        HidePill(false);
        return;
    }

    // Shell_TrayWnd always belongs to the primary monitor (avoids jumping to a lower monitor when hidden)
    HMONITOR hPrimaryMon = MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi = { sizeof(mi) };
    if (!GetMonitorInfoW(hPrimaryMon, &mi)) {
        HidePill(false);
        return;
    }

    // Improvement (v1.4.1): Hide only the pill when the taskbar auto-hides; keep the flyout open until cursor leaves.
    if (IsTaskbarSlidOffEdge(rcTaskbar, mi.rcMonitor)) {
        HidePill(false);
        return;
    }

    int tbH = rcTaskbar.bottom - rcTaskbar.top;
    if (tbH <= 0) tbH = 48;

    float s = UiScale(hWnd);
    int pillW = static_cast<int>(std::ceil(CalcPillWidthDip(state) * s));
    int pillH = static_cast<int>(std::ceil(34.0f * s));

    int x = rcTaskbar.left + settings.pillLeftOffset;
    if (settings.pillPosition == L"left_auto") {
        // Cache Widgets bounds so 60fps slide frames skip EnumChildWindows
        if (refreshWidgets || !g_widgetsCacheValid ||
            g_cachedWidgetsTbLeft != rcTaskbar.left || g_cachedWidgetsTbRight != rcTaskbar.right) {
            // Fix (v1.3.0): Track widgetsRight in a dedicated struct instead of mutating rcTaskbar.right.
            struct WidgetsSearchCtx {
                int tbLeft;
                int widgetsRight;
            };
            WidgetsSearchCtx ctx = { rcTaskbar.left, rcTaskbar.left };
            EnumChildWindows(hTaskbar, [](HWND hChild, LPARAM lParam) -> BOOL {
                if (!IsWindowVisible(hChild)) return TRUE;
                auto* pCtx = reinterpret_cast<WidgetsSearchCtx*>(lParam);
                RECT r = {};
                if (GetWindowRect(hChild, &r)) {
                    int w = r.right - r.left;
                    if (r.left >= pCtx->tbLeft - 5 && r.left <= pCtx->tbLeft + 30 && w > 60 && w < 320) {
                        if (r.right > pCtx->widgetsRight) {
                            pCtx->widgetsRight = r.right;
                        }
                    }
                }
                return TRUE;
            }, reinterpret_cast<LPARAM>(&ctx));

            g_cachedWidgetsLeft = rcTaskbar.left;
            g_cachedWidgetsRight = ctx.widgetsRight;
            g_cachedWidgetsTbLeft = rcTaskbar.left;
            g_cachedWidgetsTbRight = rcTaskbar.right;
            g_widgetsCacheValid = true;
        }

        if (g_cachedWidgetsRight > g_cachedWidgetsLeft + 50) {
            x = g_cachedWidgetsRight + static_cast<int>(8 * s) + settings.pillLeftOffset;
        }
    } else if (settings.pillPosition == L"tray_left") {
        // Improvement (v1.3.0): Anchor dynamically to TrayNotifyWnd instead of a fixed 240px offset.
        HWND hTrayNotify = FindWindowExW(hTaskbar, nullptr, L"TrayNotifyWnd", nullptr);
        RECT rcTray = {};
        if (hTrayNotify && IsWindowVisible(hTrayNotify) && GetWindowRect(hTrayNotify, &rcTray) &&
            rcTray.left > rcTaskbar.left + pillW) {
            x = rcTray.left - pillW - settings.pillLeftOffset;
        } else {
            x = rcTaskbar.right - pillW - static_cast<int>(240 * s) + settings.pillLeftOffset;
        }
    }

    int y = rcTaskbar.top + (tbH - pillH) / 2 + settings.pillYOffset;

    if (x < rcTaskbar.left + 4) x = rcTaskbar.left + 4;
    if (x + pillW > rcTaskbar.right - 4) x = rcTaskbar.right - pillW - 4;

    // Clip smoothly against primary monitor bounds so the pill tucks under the edge without bleeding to another display
    int visLeft = (std::max)(x, static_cast<int>(mi.rcMonitor.left));
    int visTop = (std::max)(y, static_cast<int>(mi.rcMonitor.top));
    int visRight = (std::min)(x + pillW, static_cast<int>(mi.rcMonitor.right));
    int visBottom = (std::min)(y + pillH, static_cast<int>(mi.rcMonitor.bottom));

    int visW = visRight - visLeft;
    int visH = visBottom - visTop;
    if (visW <= 1 || visH <= 1) {
        HidePill(false);
        return;
    }

    int srcX = visLeft - x;
    int srcY = visTop - y;

    const bool needRender = forceRender || !g_pillPlace.dibReady ||
                            g_pillPlace.fullW != pillW || g_pillPlace.fullH != pillH;
    const bool geomChanged = !g_pillPlace.valid ||
                             g_pillPlace.visX != visLeft || g_pillPlace.visY != visTop ||
                             g_pillPlace.srcX != srcX || g_pillPlace.srcY != srcY ||
                             g_pillPlace.visW != visW || g_pillPlace.visH != visH;
    const bool isVisible = IsWindowVisible(hWnd) != FALSE;

    PillPlacement next;
    next.valid = true;
    next.dibReady = g_pillPlace.dibReady;
    next.fullW = pillW;
    next.fullH = pillH;
    next.visX = visLeft;
    next.visY = visTop;
    next.srcX = srcX;
    next.srcY = srcY;
    next.visW = visW;
    next.visH = visH;

    if (needRender) {
        if (!RenderPillBitmap(hWnd, state, settings.showCaseBattery, settings.pillBgOpacity, pillW, pillH)) {
            return;
        }
        next.dibReady = true;
    }

    if (needRender || geomChanged || !isVisible) {
        g_pillPlace = next;
        // One atomic UpdateLayeredWindow moves, crops, and updates the layered surface (zero flicker / zero D2D redraw on slide)
        PresentPillWindow(hWnd, g_pillPlace);
        if (!isVisible) {
            WriteDebugLog(L"PositionTaskbarPill: Showing at (%d, %d, %d, %d) src=(%d,%d)",
                          visLeft, visTop, visW, visH, srcX, srcY);
            SetWindowPos(hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW | SWP_NOACTIVATE);
            return;
        }
    }

    bool notTopmost = (GetWindowLongPtrW(hWnd, GWL_EXSTYLE) & WS_EX_TOPMOST) == 0;
    if (notTopmost || IsTaskbarAboveWindow(hWnd, hTaskbar)) {
        SetWindowPos(hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
}

// --- Direct2D / DirectWrite Resource Management ---
static void DiscardTextFormats() {
    SafeRelease(g_pFmtPill);
    SafeRelease(g_pFmtFlyoutTitle);
    SafeRelease(g_pFmtFlyoutPct);
    SafeRelease(g_pFmtFlyoutStatus);
    SafeRelease(g_pFmtFlyoutLabel);
    SafeRelease(g_pFmtFlyoutBtn);
    SafeRelease(g_pFmtFlyoutMeta);
}

static void EnsureTextFormats() {
    if (!g_pDWriteFactory) return;

    if (!g_pFmtPill) {
        g_pDWriteFactory->CreateTextFormat(L"Ndot 57", nullptr, DWRITE_FONT_WEIGHT_NORMAL,
                                           DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                           13.0f, L"en-us", &g_pFmtPill);
        if (!g_pFmtPill) {
            g_pDWriteFactory->CreateTextFormat(L"Segoe UI Variable Text", nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD,
                                               DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                               12.0f, L"en-us", &g_pFmtPill);
        }
        if (g_pFmtPill) {
            g_pFmtPill->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            g_pFmtPill->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        }
    }

    auto initCenterFmt = [&](IDWriteTextFormat*& pFmt, const wchar_t* family, DWRITE_FONT_WEIGHT weight, float size) {
        if (pFmt) return;
        g_pDWriteFactory->CreateTextFormat(family, nullptr, weight,
                                           DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                           size, L"en-us", &pFmt);
        if (pFmt) {
            pFmt->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            pFmt->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        }
    };

    initCenterFmt(g_pFmtFlyoutTitle, L"Ndot 57", DWRITE_FONT_WEIGHT_NORMAL, 18.0f);
    initCenterFmt(g_pFmtFlyoutPct, L"Ndot 57", DWRITE_FONT_WEIGHT_NORMAL, 19.0f);
    initCenterFmt(g_pFmtFlyoutStatus, L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_SEMI_BOLD, 10.5f);
    initCenterFmt(g_pFmtFlyoutLabel, L"NType 82", DWRITE_FONT_WEIGHT_NORMAL, 11.5f);
    initCenterFmt(g_pFmtFlyoutBtn, L"NType 82", DWRITE_FONT_WEIGHT_NORMAL, 12.0f);
    initCenterFmt(g_pFmtFlyoutMeta, L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL, 9.5f);
}

static void DiscardFlyoutResources() {
    SafeRelease(g_pBmpFlyoutLeft);
    SafeRelease(g_pBmpFlyoutRight);
    SafeRelease(g_pBmpFlyoutCase);
    SafeRelease(g_pFlyoutWhiteBrush);
    SafeRelease(g_pFlyoutMutedBrush);
    SafeRelease(g_pFlyoutRedBrush);
    SafeRelease(g_pFlyoutBarTrackBrush);
    SafeRelease(g_pFlyoutHoverBrush);
    SafeRelease(g_pFlyoutPressBrush);
    SafeRelease(g_pRenderTargetFlyout);
}

static void DiscardPillResources() {
    SafeRelease(g_pBmpPillLeft);
    SafeRelease(g_pBmpPillRight);
    SafeRelease(g_pPillWhiteBrush);
    SafeRelease(g_pPillHoverBrush);
    SafeRelease(g_pPillBgBrush);
    SafeRelease(g_pPillBorderBrush);
    SafeRelease(g_pDCRenderTargetPill);

    // Fix (v1.3.0): Restore original bitmap before deleting the DIB section.
    if (g_hPillMemDC && g_hPillOldBmp) {
        SelectObject(g_hPillMemDC, g_hPillOldBmp);
        g_hPillOldBmp = nullptr;
    }
    if (g_hPillDIB) {
        DeleteObject(g_hPillDIB);
        g_hPillDIB = nullptr;
        g_pPillBits = nullptr;
    }
    if (g_hPillMemDC) {
        DeleteDC(g_hPillMemDC);
        g_hPillMemDC = nullptr;
    }
    g_pillDIBW = 0;
    g_pillDIBH = 0;
    g_pillPlace.dibReady = false;
}

static void DiscardDirect2DResources() {
    DiscardFlyoutResources();
    DiscardPillResources();
}

static void ReloadAssets() {
    DiscardDirect2DResources();
    if (g_hTaskbarPillWnd && IsWindow(g_hTaskbarPillWnd) && IsWindowVisible(g_hTaskbarPillWnd)) {
        RenderPillCurrent(g_hTaskbarPillWnd);
    }
    if (g_hFlyoutWnd && IsWindow(g_hFlyoutWnd) && IsWindowVisible(g_hFlyoutWnd)) {
        InvalidateRect(g_hFlyoutWnd, nullptr, FALSE);
    }
}

static HRESULT CreateFlyoutResources(HWND hWnd) {
    if (g_pRenderTargetFlyout) return S_OK;
    if (!g_pD2DFactory) return E_FAIL;

    EnsureTextFormats();

    RECT rc = {};
    GetClientRect(hWnd, &rc);
    D2D1_SIZE_U size = D2D1::SizeU(
        static_cast<UINT32>((std::max)(1L, rc.right - rc.left)),
        static_cast<UINT32>((std::max)(1L, rc.bottom - rc.top)));

    D2D1_RENDER_TARGET_PROPERTIES rtProps = D2D1::RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_DEFAULT,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
    D2D1_HWND_RENDER_TARGET_PROPERTIES hwndProps = D2D1::HwndRenderTargetProperties(hWnd, size);

    HRESULT hr = g_pD2DFactory->CreateHwndRenderTarget(rtProps, hwndProps, &g_pRenderTargetFlyout);
    if (FAILED(hr)) return hr;

    g_pRenderTargetFlyout->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    g_pRenderTargetFlyout->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);

    g_pRenderTargetFlyout->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 1.0f), &g_pFlyoutWhiteBrush);
    g_pRenderTargetFlyout->CreateSolidColorBrush(D2D1::ColorF(0.55f, 0.55f, 0.60f, 1.0f), &g_pFlyoutMutedBrush);
    g_pRenderTargetFlyout->CreateSolidColorBrush(D2D1::ColorF(0.95f, 0.18f, 0.18f, 1.0f), &g_pFlyoutRedBrush);
    g_pRenderTargetFlyout->CreateSolidColorBrush(D2D1::ColorF(0.18f, 0.18f, 0.22f, 1.0f), &g_pFlyoutBarTrackBrush);
    g_pRenderTargetFlyout->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.08f), &g_pFlyoutHoverBrush);
    g_pRenderTargetFlyout->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.14f), &g_pFlyoutPressBrush);

    std::wstring pathLeft = GetAssetPath(L"espeon_white_left.png");
    std::wstring pathRight = GetAssetPath(L"espeon_white_right.png");
    std::wstring pathCase = GetAssetPath(L"espeon_case.png");

    g_pBmpFlyoutLeft = LoadBitmapFromFile(g_pRenderTargetFlyout, g_pWICFactory, pathLeft.c_str(), 256);
    g_pBmpFlyoutRight = LoadBitmapFromFile(g_pRenderTargetFlyout, g_pWICFactory, pathRight.c_str(), 256);
    g_pBmpFlyoutCase = LoadBitmapFromFile(g_pRenderTargetFlyout, g_pWICFactory, pathCase.c_str(), 256);
    WriteDebugLog(L"CreateFlyoutResources: BmpL=%p, BmpR=%p, BmpCase=%p",
                  g_pBmpFlyoutLeft, g_pBmpFlyoutRight, g_pBmpFlyoutCase);

    return S_OK;
}

static HRESULT CreatePillResources() {
    if (g_pDCRenderTargetPill) return S_OK;
    if (!g_pD2DFactory) return E_FAIL;

    EnsureTextFormats();

    D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_DEFAULT,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
        0, 0,
        D2D1_RENDER_TARGET_USAGE_GDI_COMPATIBLE,
        D2D1_FEATURE_LEVEL_DEFAULT);

    HRESULT hr = g_pD2DFactory->CreateDCRenderTarget(&props, &g_pDCRenderTargetPill);
    if (FAILED(hr)) return hr;

    g_pDCRenderTargetPill->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    g_pDCRenderTargetPill->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);

    g_pDCRenderTargetPill->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 1.0f), &g_pPillWhiteBrush);
    g_pDCRenderTargetPill->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.12f), &g_pPillHoverBrush);
    g_pDCRenderTargetPill->CreateSolidColorBrush(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.75f), &g_pPillBgBrush);
    g_pDCRenderTargetPill->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.14f), &g_pPillBorderBrush);

    std::wstring pathLeft = GetAssetPath(L"espeon_white_left.png");
    std::wstring pathRight = GetAssetPath(L"espeon_white_right.png");

    g_pBmpPillLeft = LoadBitmapFromFile(g_pDCRenderTargetPill, g_pWICFactory, pathLeft.c_str(), 72);
    g_pBmpPillRight = LoadBitmapFromFile(g_pDCRenderTargetPill, g_pWICFactory, pathRight.c_str(), 72);
    WriteDebugLog(L"CreatePillResources: DCRT=%p, BmpL=%p, BmpR=%p",
                  g_pDCRenderTargetPill, g_pBmpPillLeft, g_pBmpPillRight);

    return S_OK;
}

// --- Render Taskbar Pill Bitmap (Full Uncropped Size) ---
// Improvement (v1.4.0): Separating rendering from presentation lets the taskbar
// slide animation reposition/crop at 60 FPS with zero Direct2D redraws.
static bool RenderPillBitmap(HWND hWnd, const BudsBatteryState& state, bool showCase,
                             int bgOpacity, int width, int height) {
    if (!hWnd || !IsWindow(hWnd)) return false;
    if (width <= 0 || height <= 0) return false;
    if (FAILED(CreatePillResources())) return false;
    if (!g_pDCRenderTargetPill || !g_pPillWhiteBrush || !g_pPillHoverBrush ||
        !g_pPillBgBrush || !g_pPillBorderBrush) {
        return false;
    }

    if (!g_hPillMemDC) {
        g_hPillMemDC = CreateCompatibleDC(nullptr);
        if (!g_hPillMemDC) return false;
    }

    if (!g_hPillDIB || g_pillDIBW != width || g_pillDIBH != height) {
        if (g_hPillOldBmp) {
            SelectObject(g_hPillMemDC, g_hPillOldBmp);
            g_hPillOldBmp = nullptr;
        }
        if (g_hPillDIB) {
            DeleteObject(g_hPillDIB);
            g_hPillDIB = nullptr;
            g_pPillBits = nullptr;
        }

        BITMAPINFO bi = {};
        bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
        bi.bmiHeader.biWidth = width;
        bi.bmiHeader.biHeight = -height; // Top-down
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        g_hPillDIB = CreateDIBSection(g_hPillMemDC, &bi, DIB_RGB_COLORS,
                                      reinterpret_cast<void**>(&g_pPillBits), nullptr, 0);
        if (!g_hPillDIB || !g_pPillBits) {
            g_pillDIBW = 0;
            g_pillDIBH = 0;
            return false;
        }
        g_hPillOldBmp = SelectObject(g_hPillMemDC, g_hPillDIB);
        g_pillDIBW = width;
        g_pillDIBH = height;
    }

    RECT rcTarget = { 0, 0, width, height };
    if (FAILED(g_pDCRenderTargetPill->BindDC(g_hPillMemDC, &rcTarget))) {
        return false;
    }

    float s = UiScale(hWnd);
    g_pDCRenderTargetPill->SetDpi(96.0f * s, 96.0f * s);
    float dipW = width / s;
    float dipH = height / s;

    g_pDCRenderTargetPill->BeginDraw();
    g_pDCRenderTargetPill->Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f));

    // Improvement (v1.4.1): Translucent rounded black pill background (default 75% opacity)
    // keeps earbud icons & percentages legible over bright windows or text behind the taskbar.
    const float bgAlpha = static_cast<float>((std::max)(0, (std::min)(100, bgOpacity))) / 100.0f;
    const float inset = 0.5f;
    D2D1_ROUNDED_RECT rPill = D2D1::RoundedRect(
        D2D1::RectF(inset, 2.0f + inset, dipW - inset, dipH - 2.0f - inset),
        8.0f, 8.0f);
    if (bgAlpha > 0.01f) {
        g_pPillBgBrush->SetOpacity(bgAlpha);
        g_pDCRenderTargetPill->FillRoundedRectangle(rPill, g_pPillBgBrush);
        g_pDCRenderTargetPill->DrawRoundedRectangle(rPill, g_pPillBorderBrush, 1.0f);
    }
    if (g_pillHovered) {
        g_pDCRenderTargetPill->FillRoundedRectangle(rPill, g_pPillHoverBrush);
    }

    float curX = 8.0f;
    const float iconSize = 20.0f;
    const float iconY = (dipH - iconSize) / 2.0f;

    auto DrawAspectBitmapPill = [&](ID2D1Bitmap* pBmp, float boxX, float boxY, float boxW, float boxH, float opacity) {
        if (!pBmp) return;
        D2D1_SIZE_F sz = pBmp->GetSize();
        if (sz.width <= 0.0f || sz.height <= 0.0f) return;
        float scale = (std::min)(boxW / sz.width, boxH / sz.height);
        float dw = sz.width * scale;
        float dh = sz.height * scale;
        float dx = boxX + (boxW - dw) / 2.0f;
        float dy = boxY + (boxH - dh) / 2.0f;
        g_pDCRenderTargetPill->DrawBitmap(pBmp, D2D1::RectF(dx, dy, dx + dw, dy + dh),
                                          opacity, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
    };

    auto DrawBudItem = [&](ID2D1Bitmap* pBmp, int pct, bool charging) {
        DrawAspectBitmapPill(pBmp, curX, iconY, iconSize, iconSize, 1.0f);
        const float textW = charging ? 52.0f : 40.0f;
        const float textX = curX + iconSize + 4.0f;

        wchar_t str[16];
        if (pct >= 0) {
            if (charging) swprintf_s(str, L"%d%%⚡", pct);
            else swprintf_s(str, L"%d%%", pct);
        } else {
            swprintf_s(str, L"--%%");
        }

        if (g_pFmtPill) {
            D2D1_RECT_F txtRc = D2D1::RectF(textX, 0.0f, textX + textW, dipH);
            g_pDCRenderTargetPill->DrawText(str, static_cast<UINT32>(wcslen(str)), g_pFmtPill, txtRc, g_pPillWhiteBrush);
        }
        curX += CalcPillItemWidthDip(charging);
    };

    (void)showCase; // Case battery is intentionally displayed in the flyout only, not in the taskbar pill.
    DrawBudItem(g_pBmpPillLeft, state.batteryLeft, state.chargingLeft);
    DrawBudItem(g_pBmpPillRight, state.batteryRight, state.chargingRight);

    HRESULT hrEnd = g_pDCRenderTargetPill->EndDraw();
    if (hrEnd == D2DERR_RECREATE_TARGET) {
        DiscardPillResources();
        return false;
    }
    if (FAILED(hrEnd)) return false;

    // Alpha=1 is visually invisible but keeps the entire pill clickable for hit-testing
    const int totalPx = width * height;
    for (int i = 0; i < totalPx; ++i) {
        if ((g_pPillBits[i] & 0xFF000000u) == 0u) {
            g_pPillBits[i] = 0x01000000u;
        }
    }
    return true;
}

static bool PresentPillWindow(HWND hWnd, const PillPlacement& p) {
    if (!hWnd || !IsWindow(hWnd) || !g_hPillMemDC || !g_hPillDIB) return false;
    if (p.visW <= 0 || p.visH <= 0) return false;

    HDC hdcScreen = GetDC(nullptr);
    if (!hdcScreen) return false;
    POINT ptDst = { p.visX, p.visY };
    POINT ptSrc = { p.srcX, p.srcY };
    SIZE sz = { p.visW, p.visH };
    BLENDFUNCTION blend = {};
    blend.BlendOp = AC_SRC_OVER;
    blend.BlendFlags = 0;
    blend.SourceConstantAlpha = 255;
    blend.AlphaFormat = AC_SRC_ALPHA;

    BOOL ok = UpdateLayeredWindow(hWnd, hdcScreen, &ptDst, &sz, g_hPillMemDC, &ptSrc, 0, &blend, ULW_ALPHA);
    ReleaseDC(nullptr, hdcScreen);
    return ok != FALSE;
}

static bool RenderPillCurrent(HWND hWnd) {
    if (!g_pillPlace.valid || g_pillPlace.fullW <= 0 || g_pillPlace.fullH <= 0) {
        return false;
    }
    BudsBatteryState state;
    bool showCase = true;
    int bgOpacity = 75;
    {
        SrwSharedGuard lock(g_stateLock);
        state = g_state;
    }
    {
        SrwSharedGuard lock(g_settingsLock);
        showCase = g_settings.showCaseBattery;
        bgOpacity = g_settings.pillBgOpacity;
    }
    if (!RenderPillBitmap(hWnd, state, showCase, bgOpacity, g_pillPlace.fullW, g_pillPlace.fullH)) {
        return false;
    }
    g_pillPlace.dibReady = true;
    return PresentPillWindow(hWnd, g_pillPlace);
}

// --- Taskbar Pill Window Procedure ---
static LRESULT CALLBACK PillWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_WINDOWPOSCHANGING: {
            auto* pwp = reinterpret_cast<WINDOWPOS*>(lParam);
            pwp->hwndInsertAfter = HWND_TOPMOST;
            return 0;
        }

        case WM_ERASEBKGND:
            return 1;

        case WM_SETCURSOR: {
            SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32649))); // Hand cursor
            return TRUE;
        }

        case WM_MOUSEMOVE: {
            if (!g_pillHovered) {
                g_pillHovered = true;
                TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hWnd, 0 };
                TrackMouseEvent(&tme);
                RenderPillCurrent(hWnd);
            }
            return 0;
        }

        case WM_MOUSELEAVE: {
            if (g_pillHovered) {
                g_pillHovered = false;
                RenderPillCurrent(hWnd);
            }
            return 0;
        }

        case WM_LBUTTONUP: {
            ToggleFlyout();
            return 0;
        }

        case WM_RBUTTONUP: {
            POINT pt;
            GetCursorPos(&pt);
            HMENU hMenu = CreatePopupMenu();
            InsertMenuW(hMenu, 0, MF_BYPOSITION | MF_STRING, 201, L"⚡ Reconnect & Sync");
            InsertMenuW(hMenu, 1, MF_BYPOSITION | MF_SEPARATOR, 0, nullptr);
            InsertMenuW(hMenu, 2, MF_BYPOSITION | MF_STRING, 202, L"Open Controls Flyout");

            SetForegroundWindow(hWnd);
            int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON,
                                     pt.x, pt.y, 0, hWnd, nullptr);
            PostMessageW(hWnd, WM_NULL, 0, 0);
            DestroyMenu(hMenu);

            if (cmd == 201) {
                ReloadAssets();
                RequestForceSync();
            } else if (cmd == 202) {
                ToggleFlyout();
            }
            return 0;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            BeginPaint(hWnd, &ps);
            RenderPillCurrent(hWnd);
            EndPaint(hWnd, &ps);
            return 0;
        }

        case WM_DESTROY:
            return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

// --- Flyout Button Layout Helper ---
struct FlyoutLayout {
    D2D1_RECT_F ancBtn;
    D2D1_RECT_F transBtn;
    D2D1_RECT_F offBtn;
    D2D1_RECT_F syncBtn;
};

static FlyoutLayout GetFlyoutLayout(float width) {
    FlyoutLayout l = {};
    const float colY = 66.0f;
    const float imgBoxH = 68.0f;
    // Leave room for the case sub-label and the full-width battery updated timestamp line
    const float ancHeaderY = colY + imgBoxH + 92.0f; // 226.0f
    const float btnY = ancHeaderY + 22.0f;           // 248.0f
    const float btnW = 104.0f;
    const float btnH = 36.0f;
    const float btnGap = 8.0f;
    const float btnStartX = (width - (btnW * 3.0f + btnGap * 2.0f)) / 2.0f;

    l.ancBtn = D2D1::RectF(btnStartX, btnY, btnStartX + btnW, btnY + btnH);
    l.transBtn = D2D1::RectF(btnStartX + btnW + btnGap, btnY, btnStartX + (btnW + btnGap) + btnW, btnY + btnH);
    l.offBtn = D2D1::RectF(btnStartX + (btnW + btnGap) * 2.0f, btnY, btnStartX + (btnW + btnGap) * 2.0f + btnW, btnY + btnH);

    const float footY = btnY + btnH + 16.0f; // 300.0f
    l.syncBtn = D2D1::RectF(20.0f, footY - 4.0f, width - 20.0f, footY + 24.0f);
    return l;
}

static bool PtInRectF(const D2D1_RECT_F& r, float x, float y) {
    return (x >= r.left && x <= r.right && y >= r.top && y <= r.bottom);
}

static int GetFlyoutButtonAtPoint(HWND hWnd, int px, int py) {
    RECT rc = {};
    GetClientRect(hWnd, &rc);
    float s = UiScale(hWnd);
    float width = static_cast<float>(rc.right - rc.left) / s;
    float x = static_cast<float>(px) / s;
    float y = static_cast<float>(py) / s;
    FlyoutLayout l = GetFlyoutLayout(width);

    if (PtInRectF(l.ancBtn, x, y)) return 1;
    if (PtInRectF(l.transBtn, x, y)) return 2;
    if (PtInRectF(l.offBtn, x, y)) return 3;
    if (PtInRectF(l.syncBtn, x, y)) return 4;
    return 0;
}

// --- Render Flyout Dashboard: Minimalist Nothing OS Aesthetic ---
static void RenderFlyout(HWND hWnd) {
    if (FAILED(CreateFlyoutResources(hWnd))) return;
    if (!g_pRenderTargetFlyout || !g_pFlyoutWhiteBrush || !g_pFlyoutMutedBrush ||
        !g_pFlyoutRedBrush || !g_pFlyoutBarTrackBrush || !g_pFlyoutHoverBrush || !g_pFlyoutPressBrush) {
        return;
    }

    RECT rc = {};
    GetClientRect(hWnd, &rc);
    float s = UiScale(hWnd);
    g_pRenderTargetFlyout->SetDpi(96.0f * s, 96.0f * s);
    float width = static_cast<float>(rc.right - rc.left) / s;

    BudsBatteryState state;
    {
        SrwSharedGuard lock(g_stateLock);
        state = g_state;
    }

    g_pRenderTargetFlyout->BeginDraw();
    g_pRenderTargetFlyout->Clear(D2D1::ColorF(0.08f, 0.08f, 0.10f, 0.40f));

    auto DrawAspectBitmapFlyout = [&](ID2D1Bitmap* pBmp, float boxX, float boxY, float boxW, float boxH, float opacity) {
        if (!pBmp) return;
        D2D1_SIZE_F sz = pBmp->GetSize();
        if (sz.width <= 0.0f || sz.height <= 0.0f) return;
        float scale = (std::min)(boxW / sz.width, boxH / sz.height);
        float dw = sz.width * scale;
        float dh = sz.height * scale;
        float dx = boxX + (boxW - dw) / 2.0f;
        float dy = boxY + (boxH - dh) / 2.0f;
        g_pRenderTargetFlyout->DrawBitmap(pBmp, D2D1::RectF(dx, dy, dx + dw, dy + dh),
                                          opacity, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
    };

    // 1. Title
    if (g_pFmtFlyoutTitle) {
        D2D1_RECT_F titleRc = D2D1::RectF(0.0f, 16.0f, width, 40.0f);
        g_pRenderTargetFlyout->DrawText(L"CMF BUDS PRO 2", 14, g_pFmtFlyoutTitle, titleRc, g_pFlyoutWhiteBrush);
    }

    // 2. Status
    if (g_pFmtFlyoutStatus) {
        float dotX = width / 2.0f - 42.0f;
        float dotY = 50.0f;
        ID2D1SolidColorBrush* stBrush = state.connected ? g_pFlyoutWhiteBrush : g_pFlyoutMutedBrush;
        g_pRenderTargetFlyout->FillEllipse(D2D1::Ellipse(D2D1::Point2F(dotX, dotY), 2.5f, 2.5f), stBrush);

        const wchar_t* stStr = state.connected ? L"CONNECTED" : L"OFFLINE";
        D2D1_RECT_F stRc = D2D1::RectF(0.0f, 43.0f, width, 59.0f);
        g_pRenderTargetFlyout->DrawText(stStr, static_cast<UINT32>(wcslen(stStr)), g_pFmtFlyoutStatus, stRc, stBrush);
    }

    // 3. Three columns: Left, Right, Case
    const float colW = 106.0f;
    const float colGap = 10.0f;
    const float startX = (width - (colW * 3.0f + colGap * 2.0f)) / 2.0f;
    const float colY = 66.0f;
    const float imgBoxH = 68.0f;

    auto DrawBudCol = [&](float x, const wchar_t* label, ID2D1Bitmap* pBmp, int pct, bool charging,
                          bool dimmed, const std::wstring& subText) {
        DrawAspectBitmapFlyout(pBmp, x, colY, colW, imgBoxH, dimmed ? 0.68f : 1.0f);

        if (g_pFmtFlyoutLabel) {
            D2D1_RECT_F lblRc = D2D1::RectF(x, colY + imgBoxH + 4.0f, x + colW, colY + imgBoxH + 20.0f);
            g_pRenderTargetFlyout->DrawText(label, static_cast<UINT32>(wcslen(label)), g_pFmtFlyoutLabel, lblRc, g_pFlyoutMutedBrush);
        }

        wchar_t strPct[16];
        if (pct >= 0) {
            if (charging) swprintf_s(strPct, L"%d%%⚡", pct);
            else swprintf_s(strPct, L"%d%%", pct);
        } else {
            swprintf_s(strPct, L"--%%");
        }

        ID2D1SolidColorBrush* valBrush = dimmed ? g_pFlyoutMutedBrush : g_pFlyoutWhiteBrush;
        if (g_pFmtFlyoutPct) {
            D2D1_RECT_F pctRc = D2D1::RectF(x, colY + imgBoxH + 22.0f, x + colW, colY + imgBoxH + 46.0f);
            g_pRenderTargetFlyout->DrawText(strPct, static_cast<UINT32>(wcslen(strPct)), g_pFmtFlyoutPct, pctRc, valBrush);
        }

        const float barW = 60.0f;
        const float barX = x + (colW - barW) / 2.0f;
        const float barY = colY + imgBoxH + 48.0f;
        g_pRenderTargetFlyout->FillRectangle(D2D1::RectF(barX, barY, barX + barW, barY + 2.0f), g_pFlyoutBarTrackBrush);
        if (pct > 0) {
            float fillW = (std::min)(barW, barW * static_cast<float>(pct) / 100.0f);
            g_pRenderTargetFlyout->FillRectangle(D2D1::RectF(barX, barY, barX + fillW, barY + 2.0f), valBrush);
        }

        if (!subText.empty() && g_pFmtFlyoutMeta) {
            D2D1_RECT_F metaRc = D2D1::RectF(x, barY + 5.0f, x + colW, barY + 19.0f);
            g_pRenderTargetFlyout->DrawText(subText.c_str(), static_cast<UINT32>(subText.size()),
                                            g_pFmtFlyoutMeta, metaRc, g_pFlyoutMutedBrush);
        }
    };

    const time_t nowTime = time(nullptr);
    g_lastFlyoutMinRendered = nowTime / 60;

    bool caseLive = false;
    const int displayCasePct = GetEffectiveCaseBattery(state, &caseLive);
    std::wstring caseSubText;
    if (displayCasePct >= 0 && state.lastKnownCaseUpdated > 0) {
        caseSubText = (caseLive ? L"LIVE · " : L"LAST · ") + FormatTimeHHMM(state.lastKnownCaseUpdated);
    } else if (displayCasePct < 0) {
        caseSubText = L"NO DATA";
    }

    DrawBudCol(startX, L"LEFT", g_pBmpFlyoutLeft, state.batteryLeft, state.chargingLeft, false, L"");
    DrawBudCol(startX + colW + colGap, L"RIGHT", g_pBmpFlyoutRight, state.batteryRight, state.chargingRight, false, L"");
    DrawBudCol(startX + (colW + colGap) * 2.0f, L"CASE", g_pBmpFlyoutCase,
               displayCasePct, caseLive && state.chargingCase, !caseLive, caseSubText);

    // Last battery update timestamp line centered below the 3 columns
    if (g_pFmtFlyoutMeta) {
        std::wstring updText;
        if (state.lastUpdated > 0) {
            updText = L"UPDATED " + FormatTimeHHMM(state.lastUpdated) + L" (" + FormatRelativeAge(state.lastUpdated, nowTime) + L")";
        } else if (state.lastKnownCaseUpdated > 0) {
            updText = L"CASE UPDATED " + FormatTimeHHMM(state.lastKnownCaseUpdated) + L" (" + FormatRelativeAge(state.lastKnownCaseUpdated, nowTime) + L")";
        }
        if (!updText.empty()) {
            D2D1_RECT_F updRc = D2D1::RectF(12.0f, colY + imgBoxH + 70.0f, width - 12.0f, colY + imgBoxH + 85.0f);
            g_pRenderTargetFlyout->DrawText(updText.c_str(), static_cast<UINT32>(updText.size()),
                                            g_pFmtFlyoutMeta, updRc, g_pFlyoutMutedBrush);
        }
    }

    // 4. Noise Control
    FlyoutLayout l = GetFlyoutLayout(width);
    const float ancHeaderY = l.ancBtn.top - 22.0f;
    if (g_pFmtFlyoutLabel) {
        D2D1_RECT_F ancLblRc = D2D1::RectF(0.0f, ancHeaderY, width, ancHeaderY + 16.0f);
        g_pRenderTargetFlyout->DrawText(L"NOISE CONTROL", 13, g_pFmtFlyoutLabel, ancLblRc, g_pFlyoutMutedBrush);
    }

    auto DrawAncBtn = [&](int modeVal, const wchar_t* btnLabel, const D2D1_RECT_F& btnRc, int btnIdx) {
        bool active = (state.ancMode == modeVal);
        bool hovered = (g_flyoutHoveredBtn == btnIdx);
        bool pressed = (g_flyoutPressedBtn == btnIdx);

        if (hovered || pressed) {
            D2D1_ROUNDED_RECT rHover = D2D1::RoundedRect(btnRc, 6.0f, 6.0f);
            g_pRenderTargetFlyout->FillRoundedRectangle(rHover, pressed ? g_pFlyoutPressBrush : g_pFlyoutHoverBrush);
        }

        if (g_pFmtFlyoutBtn) {
            D2D1_RECT_F txtRc = D2D1::RectF(btnRc.left, btnRc.top + 4.0f, btnRc.right, btnRc.top + 22.0f);
            g_pRenderTargetFlyout->DrawText(btnLabel, static_cast<UINT32>(wcslen(btnLabel)), g_pFmtFlyoutBtn, txtRc,
                                            (active || hovered) ? g_pFlyoutWhiteBrush : g_pFlyoutMutedBrush);
        }

        if (active) {
            float dotX = (btnRc.left + btnRc.right) / 2.0f;
            float dotY = btnRc.top + 26.0f;
            g_pRenderTargetFlyout->FillEllipse(D2D1::Ellipse(D2D1::Point2F(dotX, dotY), 2.5f, 2.5f), g_pFlyoutRedBrush);
        }
    };

    DrawAncBtn(1, L"ANC", l.ancBtn, 1);
    DrawAncBtn(2, L"TRANSPARENT", l.transBtn, 2);
    DrawAncBtn(3, L"OFF", l.offBtn, 3);

    // 5. Footer: Reconnect & Sync
    bool syncHovered = (g_flyoutHoveredBtn == 4);
    bool syncPressed = (g_flyoutPressedBtn == 4);
    if (syncHovered || syncPressed) {
        D2D1_ROUNDED_RECT rSyncHover = D2D1::RoundedRect(l.syncBtn, 6.0f, 6.0f);
        g_pRenderTargetFlyout->FillRoundedRectangle(rSyncHover, syncPressed ? g_pFlyoutPressBrush : g_pFlyoutHoverBrush);
    }

    if (g_pFmtFlyoutLabel) {
        D2D1_RECT_F syncTxtRc = D2D1::RectF(l.syncBtn.left, l.syncBtn.top + 4.0f, l.syncBtn.right, l.syncBtn.bottom - 4.0f);
        g_pRenderTargetFlyout->DrawText(L"RECONNECT & SYNC", 16, g_pFmtFlyoutLabel, syncTxtRc,
                                        syncHovered ? g_pFlyoutWhiteBrush : g_pFlyoutMutedBrush);
    }

    HRESULT hrEnd = g_pRenderTargetFlyout->EndDraw();
    if (hrEnd == D2DERR_RECREATE_TARGET) {
        DiscardFlyoutResources();
    }
}

static LRESULT CALLBACK FlyoutWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            ApplyAcrylicBlur(hWnd, 0xCC101014);
            return 0;
        }

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            BeginPaint(hWnd, &ps);
            RenderFlyout(hWnd);
            EndPaint(hWnd, &ps);
            return 0;
        }

        case WM_ACTIVATE: {
            if (LOWORD(wParam) == WA_INACTIVE) {
                POINT pt = {};
                GetCursorPos(&pt);
                // Keep the flyout open if deactivation happened while the cursor is still over it or the pill
                if (PtInWindowRect(hWnd, pt) || PtInWindowRect(g_hTaskbarPillWnd, pt)) {
                    return 0;
                }
                CloseFlyout();
            }
            return 0;
        }

        case WM_SETCURSOR: {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hWnd, &pt);
            if (GetFlyoutButtonAtPoint(hWnd, pt.x, pt.y) > 0) {
                SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32649))); // Hand cursor
            } else {
                SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32512))); // Arrow
            }
            return TRUE;
        }

        case WM_MOUSEMOVE: {
            int hovered = GetFlyoutButtonAtPoint(hWnd, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (hovered != g_flyoutHoveredBtn) {
                g_flyoutHoveredBtn = hovered;
                TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hWnd, 0 };
                TrackMouseEvent(&tme);
                InvalidateRect(hWnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_MOUSELEAVE: {
            if (g_flyoutHoveredBtn != 0) {
                g_flyoutHoveredBtn = 0;
                InvalidateRect(hWnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_CAPTURECHANGED: {
            if (g_flyoutPressedBtn != 0) {
                g_flyoutPressedBtn = 0;
                InvalidateRect(hWnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_LBUTTONDOWN: {
            int clicked = GetFlyoutButtonAtPoint(hWnd, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (clicked > 0) {
                g_flyoutPressedBtn = clicked;
                SetCapture(hWnd);
                InvalidateRect(hWnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_LBUTTONUP: {
            int pressed = g_flyoutPressedBtn;
            g_flyoutPressedBtn = 0;
            if (GetCapture() == hWnd) ReleaseCapture();
            int released = GetFlyoutButtonAtPoint(hWnd, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));

            if (released > 0 && released == pressed) {
                if (released >= 1 && released <= 3) {
                    {
                        SrwExclusiveGuard lock(g_stateLock);
                        g_state.ancMode = released;
                    }
                    RequestAncChange(released);
                } else if (released == 4) {
                    ReloadAssets();
                    RequestForceSync();
                }
            }
            if (pressed != 0) {
                InvalidateRect(hWnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_SIZE: {
            if (g_pRenderTargetFlyout) {
                RECT rc = {};
                GetClientRect(hWnd, &rc);
                g_pRenderTargetFlyout->Resize(D2D1::SizeU(
                    static_cast<UINT32>((std::max)(1L, rc.right - rc.left)),
                    static_cast<UINT32>((std::max)(1L, rc.bottom - rc.top))));
            }
            InvalidateRect(hWnd, nullptr, FALSE);
            return 0;
        }

        case WM_DESTROY: {
            DiscardFlyoutResources();
            return 0;
        }
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

static void ToggleFlyout() {
    if (!g_hFlyoutWnd || !IsWindow(g_hFlyoutWnd)) return;

    if (IsWindowVisible(g_hFlyoutWnd)) {
        CloseFlyout();
        return;
    }

    // Refuse to open the flyout while offline if hideWhenDisconnected is enabled
    {
        ModSettings settings;
        BudsBatteryState state;
        {
            SrwSharedGuard lock(g_settingsLock);
            settings = g_settings;
        }
        {
            SrwSharedGuard lock(g_stateLock);
            state = g_state;
        }
        if (!ShouldRunTaskbarTimer(settings, state)) return;
    }

    // Improvement (v1.3.0): Reuse cached bitmaps/targets on open instead of ReloadAssets()
    RequestForceSync();

    RECT rcPill = {};
    if (g_hTaskbarPillWnd && IsWindow(g_hTaskbarPillWnd) && IsWindowVisible(g_hTaskbarPillWnd)) {
        GetWindowRect(g_hTaskbarPillWnd, &rcPill);
    } else {
        HWND hTb = FindWindowW(L"Shell_TrayWnd", nullptr);
        if (hTb) GetWindowRect(hTb, &rcPill);
    }

    float s = UiScale(g_hFlyoutWnd);
    int gap = static_cast<int>(12 * s);
    int margin = static_cast<int>(8 * s);
    int flyoutW = static_cast<int>(380 * s);
    int flyoutH = static_cast<int>(348 * s);
    int flyoutX = rcPill.left;
    int flyoutY = rcPill.top - flyoutH - gap;

    HMONITOR mon = MonitorFromWindow(g_hTaskbarPillWnd ? g_hTaskbarPillWnd : g_hFlyoutWnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = { sizeof(mi) };
    if (GetMonitorInfoW(mon, &mi)) {
        if (flyoutX < mi.rcWork.left + margin) flyoutX = mi.rcWork.left + margin;
        if (flyoutX + flyoutW > mi.rcWork.right - margin) flyoutX = mi.rcWork.right - flyoutW - margin;
        if (flyoutY < mi.rcWork.top + margin) flyoutY = rcPill.bottom + gap;
    }

    SetWindowPos(g_hFlyoutWnd, HWND_TOPMOST, flyoutX, flyoutY, flyoutW, flyoutH, SWP_SHOWWINDOW);
    SetForegroundWindow(g_hFlyoutWnd);
    StartFlyoutHoverTimer();
    InvalidateRect(g_hFlyoutWnd, nullptr, FALSE);
}

// --- Hidden Tray Window for Notification Dispatching ---
static LRESULT CALLBACK TrayWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (g_uTaskbarRestartMsg != 0 && msg == g_uTaskbarRestartMsg) {
        g_widgetsCacheValid = false;
        g_pillPlace.valid = false;
        UnhookTaskbarHooks();
        if (g_hTaskbarPillWnd && IsWindow(g_hTaskbarPillWnd)) {
            PositionTaskbarPill(g_hTaskbarPillWnd, true, true);
        }
        return 0;
    }

    switch (msg) {
        case WM_APP_DATA_UPDATED: {
            ModSettings settings;
            BudsBatteryState state;
            {
                SrwSharedGuard lock(g_settingsLock);
                settings = g_settings;
            }
            {
                SrwSharedGuard lock(g_stateLock);
                state = g_state;
            }

            SyncTaskbarTimer(hWnd, settings, state);

            if (g_hTaskbarPillWnd && IsWindow(g_hTaskbarPillWnd)) {
                PositionTaskbarPill(g_hTaskbarPillWnd, true, true);
            }
            if (g_hFlyoutWnd && IsWindowVisible(g_hFlyoutWnd)) {
                InvalidateRect(g_hFlyoutWnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_TIMER: {
            if (wParam == IDT_UI_TICK_TIMER && g_hTaskbarPillWnd && IsWindow(g_hTaskbarPillWnd)) {
                PositionTaskbarPill(g_hTaskbarPillWnd, false, true);
            } else if (wParam == IDT_TASKBAR_SYNC_TIMER && g_hTaskbarPillWnd && IsWindow(g_hTaskbarPillWnd)) {
                // Burst 60 FPS sync while the taskbar is sliding; auto-stops ~250ms after settling
                PositionTaskbarPill(g_hTaskbarPillWnd, false, false);
                HWND hTb = FindWindowW(L"Shell_TrayWnd", nullptr);
                RECT rcTb = {};
                if (!hTb || !GetWindowRect(hTb, &rcTb)) {
                    StopTaskbarAnimBurstTimer();
                } else if (EqualRect(&rcTb, &g_lastAnimTbRect)) {
                    if (++g_tbStableTicks >= 16) {
                        StopTaskbarAnimBurstTimer();
                    }
                } else {
                    g_lastAnimTbRect = rcTb;
                    g_tbStableTicks = 0;
                }
            } else if (wParam == IDT_FLYOUT_HOVER_TIMER) {
                // Improvement (v1.4.1): Close flyout 1 second after cursor leaves both flyout and pill
                if (!g_hFlyoutWnd || !IsWindow(g_hFlyoutWnd) || !IsWindowVisible(g_hFlyoutWnd)) {
                    CloseFlyout();
                    return 0;
                }
                POINT pt = {};
                GetCursorPos(&pt);
                const bool inside = PtInWindowRect(g_hFlyoutWnd, pt) || PtInWindowRect(g_hTaskbarPillWnd, pt);
                if (inside) {
                    g_flyoutCursorLeftAt = 0;
                } else {
                    ULONGLONG now = GetTickCount64();
                    if (g_flyoutCursorLeftAt == 0) {
                        g_flyoutCursorLeftAt = now;
                    } else if (now - g_flyoutCursorLeftAt >= FLYOUT_LEAVE_CLOSE_DELAY_MS) {
                        CloseFlyout();
                        return 0;
                    }
                }
                // Refresh relative timestamp ("JUST NOW" -> "1m AGO") once per minute while open
                time_t curMin = time(nullptr) / 60;
                if (curMin != g_lastFlyoutMinRendered) {
                    InvalidateRect(g_hFlyoutWnd, nullptr, FALSE);
                }
            }
            return 0;
        }
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

static DWORD WINAPI BluetoothWorkerEntry(LPVOID) {
    try {
        BluetoothWorkerProc();
    } catch (...) {
        WriteDebugLog(L"BluetoothWorkerEntry: swallowed unexpected exception");
    }
    return 0;
}

// --- Dedicated UI Thread Procedure ---
static void UIThreadProc() {
    // Fix (v1.4.4): Only run UI + Bluetooth worker in the single explorer.exe owning Shell_TrayWnd.
    // Transient/secondary explorer.exe processes exit silently without touching BT or D2D.
    const DWORD selfPid = GetCurrentProcessId();
    HWND hTbCheck = nullptr;
    for (int attempt = 0; attempt < 120; ++attempt) {
        if (WaitForSingleObject(g_stopEvent, 0) == WAIT_OBJECT_0) return;
        hTbCheck = FindWindowW(L"Shell_TrayWnd", nullptr);
        if (hTbCheck && IsWindow(hTbCheck)) break;
        if (WaitForSingleObject(g_stopEvent, 250) == WAIT_OBJECT_0) return;
    }
    if (!hTbCheck || !IsWindow(hTbCheck)) {
        WriteDebugLog(L"UIThreadProc: Shell_TrayWnd not found within 30s, exiting");
        return;
    }
    DWORD tbPid = 0;
    GetWindowThreadProcessId(hTbCheck, &tbPid);
    if (tbPid != selfPid) {
        WriteDebugLog(L"UIThreadProc: skipping non-shell explorer.exe (self=%lu shell=%lu)", selfPid, tbPid);
        return;
    }

    const DWORD tid = GetCurrentThreadId();
    g_uiThreadId.store(tid, std::memory_order_release);
    if (WaitForSingleObject(g_stopEvent, 0) == WAIT_OBJECT_0) {
        g_uiThreadId.store(0, std::memory_order_release);
        return;
    }
    WriteDebugLog(L"UIThreadProc: started in shell thread %lu (pid=%lu)", tid, selfPid);

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    // Note: AddFontResourceExW registers fonts for GDI; install Ndot 57 / NType 82 system-wide for DirectWrite.
    std::wstring fontNdotPath = GetAssetPath(L"Fonts\\ndot_57.otf");
    std::wstring fontNTypePath = GetAssetPath(L"Fonts\\ntype82_regular.otf");
    int r1 = AddFontResourceExW(fontNdotPath.c_str(), FR_PRIVATE, nullptr);
    int r2 = AddFontResourceExW(fontNTypePath.c_str(), FR_PRIVATE, nullptr);
    WriteDebugLog(L"UIThreadProc: Loaded fonts ndot_57=%d, ntype82=%d", r1, r2);

    HRESULT hrD2D = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &g_pD2DFactory);
    HRESULT hrDW = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                       reinterpret_cast<IUnknown**>(&g_pDWriteFactory));
    HRESULT hrWIC = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                     IID_PPV_ARGS(&g_pWICFactory));
    WriteDebugLog(L"UIThreadProc: hrD2D=0x%08X, hrDW=0x%08X, hrWIC=0x%08X",
                  static_cast<unsigned int>(hrD2D), static_cast<unsigned int>(hrDW), static_cast<unsigned int>(hrWIC));

    HINSTANCE hInst = GetModuleHandleW(nullptr);

    WNDCLASSEXW wcTray = {};
    wcTray.cbSize = sizeof(wcTray);
    wcTray.lpfnWndProc = TrayWndProc;
    wcTray.hInstance = hInst;
    wcTray.lpszClassName = L"CMFBudsTrayWndClass";
    RegisterClassExW(&wcTray);

    WNDCLASSEXW wcFlyout = {};
    wcFlyout.cbSize = sizeof(wcFlyout);
    wcFlyout.lpfnWndProc = FlyoutWndProc;
    wcFlyout.hInstance = hInst;
    wcFlyout.lpszClassName = L"CMFBudsFlyoutWndClass";
    wcFlyout.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    RegisterClassExW(&wcFlyout);

    WNDCLASSEXW wcPill = {};
    wcPill.cbSize = sizeof(wcPill);
    wcPill.lpfnWndProc = PillWndProc;
    wcPill.hInstance = hInst;
    wcPill.lpszClassName = L"CMFBudsTaskbarPillWndClass";
    wcPill.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32649));
    RegisterClassExW(&wcPill);

    HWND hTray = CreateWindowExW(0, L"CMFBudsTrayWndClass", L"CMFBudsTray",
                                 WS_OVERLAPPED, 0, 0, 0, 0, nullptr, nullptr, hInst, nullptr);
    g_hTrayWnd.store(hTray, std::memory_order_release);

    g_uTaskbarRestartMsg = RegisterWindowMessageW(L"TaskbarCreated");

    g_hFlyoutWnd = CreateWindowExW(
        WS_EX_TOOLWINDOW | WS_EX_TOPMOST,
        L"CMFBudsFlyoutWndClass",
        L"CMF Buds Controls",
        WS_POPUP,
        0, 0, 380, 348,
        nullptr, nullptr, hInst, nullptr);

    g_hTaskbarPillWnd = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST,
        L"CMFBudsTaskbarPillWndClass",
        L"CMF Buds Widget",
        WS_POPUP,
        0, 0, 190, 34,
        nullptr, nullptr, hInst, nullptr);

    WriteDebugLog(L"UIThreadProc: TrayWnd=%p, FlyoutWnd=%p, PillWnd=%p, err=%lu",
                  hTray, g_hFlyoutWnd, g_hTaskbarPillWnd, GetLastError());

    // Start hidden until live connection + data satisfy ShouldShowTaskbarPill()
    {
        ModSettings settings;
        BudsBatteryState state;
        {
            SrwSharedGuard lock(g_settingsLock);
            settings = g_settings;
        }
        {
            SrwSharedGuard lock(g_stateLock);
            state = g_state;
        }
        SyncTaskbarTimer(hTray, settings, state);
        PositionTaskbarPill(g_hTaskbarPillWnd, false, true);
    }

    // Start Bluetooth worker only inside the confirmed shell process
    HANDLE hWorker = CreateThread(nullptr, 0, BluetoothWorkerEntry, nullptr, 0, nullptr);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (g_stopEvent) SetEvent(g_stopEvent);
    if (hWorker) {
        WaitForSingleObject(hWorker, 4000);
        CloseHandle(hWorker);
        hWorker = nullptr;
    }

    CloseFlyout();
    UnhookTaskbarHooks();
    if (hTray) {
        if (g_tickTimerActive) {
            KillTimer(hTray, IDT_UI_TICK_TIMER);
            g_tickTimerActive = false;
        }
        DestroyWindow(hTray);
        g_hTrayWnd.store(nullptr, std::memory_order_release);
    }
    if (g_hTaskbarPillWnd && IsWindow(g_hTaskbarPillWnd)) {
        DestroyWindow(g_hTaskbarPillWnd);
        g_hTaskbarPillWnd = nullptr;
    }
    if (g_hFlyoutWnd && IsWindow(g_hFlyoutWnd)) {
        DestroyWindow(g_hFlyoutWnd);
        g_hFlyoutWnd = nullptr;
    }

    UnregisterClassW(L"CMFBudsTaskbarPillWndClass", hInst);
    UnregisterClassW(L"CMFBudsFlyoutWndClass", hInst);
    UnregisterClassW(L"CMFBudsTrayWndClass", hInst);

    DiscardDirect2DResources();
    DiscardTextFormats();
    SafeRelease(g_pWICFactory);
    SafeRelease(g_pDWriteFactory);
    SafeRelease(g_pD2DFactory);

    RemoveFontResourceExW(fontNdotPath.c_str(), FR_PRIVATE, nullptr);
    RemoveFontResourceExW(fontNTypePath.c_str(), FR_PRIVATE, nullptr);

    CoUninitialize();
    g_uiThreadId.store(0, std::memory_order_release);
}

static DWORD WINAPI UIThreadEntry(LPVOID) {
    try {
        UIThreadProc();
    } catch (...) {
        WriteDebugLog(L"UIThreadEntry: swallowed unexpected exception");
        g_uiThreadId.store(0, std::memory_order_release);
    }
    return 0;
}

// --- Load Windhawk Mod Settings (returns true if BT settings changed) ---
// Improvement (v1.3.0): Reads boolean settings cleanly via Wh_GetIntSetting and
// trims whitespace from deviceMac.
static bool LoadModSettings() {
#ifndef WH_STANDALONE_RUNNER
    ModSettings next;
    int poll = Wh_GetIntSetting(L"pollIntervalSec");
    next.pollIntervalSec = (poll >= 5 && poll <= 3600) ? poll : 30;

    int leftOffset = Wh_GetIntSetting(L"pillLeftOffset");
    next.pillLeftOffset = (leftOffset >= 0) ? leftOffset : 16;

    next.pillYOffset = Wh_GetIntSetting(L"pillYOffset");

    PCWSTR posVal = Wh_GetStringSetting(L"pillPosition");
    next.pillPosition = (posVal && wcslen(posVal) > 0) ? posVal : L"left_auto";
    Wh_FreeStringSetting(posVal);

    PCWSTR macVal = Wh_GetStringSetting(L"deviceMac");
    next.deviceMac = (macVal && wcslen(macVal) > 0) ? TrimWhitespace(macVal) : L"auto";
    if (next.deviceMac.empty()) next.deviceMac = L"auto";
    Wh_FreeStringSetting(macVal);

    next.showTaskbarPill = (Wh_GetIntSetting(L"showTaskbarPill") != 0);
    next.hideWhenDisconnected = (Wh_GetIntSetting(L"hideWhenDisconnected") != 0);
    next.showCaseBattery = (Wh_GetIntSetting(L"showCaseBattery") != 0);
    int opacity = Wh_GetIntSetting(L"pillBgOpacity");
    next.pillBgOpacity = (opacity >= 0 && opacity <= 100) ? opacity : 75;
    next.enableDebugLog = (Wh_GetIntSetting(L"enableDebugLog") != 0);

    g_enableDebugLog.store(next.enableDebugLog, std::memory_order_relaxed);

    bool btChanged = false;
    {
        SrwExclusiveGuard lock(g_settingsLock);
        btChanged = (_wcsicmp(g_settings.deviceMac.c_str(), next.deviceMac.c_str()) != 0 ||
                     g_settings.pollIntervalSec != next.pollIntervalSec);
        g_settings = std::move(next);
    }
    return btChanged;
#else
    return false;
#endif
}

// --- Windhawk Lifecycle Callbacks ---
BOOL Wh_ModInit() {
    LoadModSettings();
    LoadLastKnownCaseBattery();
    WriteDebugLog(L"CMF Buds ModInit v1.4.4 starting");

    g_stopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_wakeEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!g_stopEvent || !g_wakeEvent) {
        if (g_stopEvent) { CloseHandle(g_stopEvent); g_stopEvent = nullptr; }
        if (g_wakeEvent) { CloseHandle(g_wakeEvent); g_wakeEvent = nullptr; }
        return FALSE;
    }

    // Non-blocking: UIThreadEntry verifies Shell_TrayWnd ownership before creating windows or BT thread.
    g_uiThread = CreateThread(nullptr, 0, UIThreadEntry, nullptr, 0, nullptr);
    if (!g_uiThread) {
        CloseHandle(g_stopEvent); g_stopEvent = nullptr;
        CloseHandle(g_wakeEvent); g_wakeEvent = nullptr;
        return FALSE;
    }

    WriteDebugLog(L"CMF Buds ModInit v1.4.4 completed");
    return TRUE;
}

void Wh_ModUninit() {
    WriteDebugLog(L"CMF Buds ModUninit v1.4.4 starting");

    if (g_stopEvent) SetEvent(g_stopEvent);

    DWORD uiTid = g_uiThreadId.load(std::memory_order_acquire);
    if (uiTid != 0) {
        PostThreadMessageW(uiTid, WM_QUIT, 0, 0);
    }

    bool joined = true;
    if (g_uiThread) {
        joined = (WaitForSingleObject(g_uiThread, 6000) == WAIT_OBJECT_0);
        CloseHandle(g_uiThread);
        g_uiThread = nullptr;
    }

    if (joined) {
        if (g_stopEvent) { CloseHandle(g_stopEvent); g_stopEvent = nullptr; }
        if (g_wakeEvent) { CloseHandle(g_wakeEvent); g_wakeEvent = nullptr; }
    }

    WriteDebugLog(L"CMF Buds ModUninit v1.4.4 completed cleanly (joined=%d)", static_cast<int>(joined));
}

void Wh_ModSettingsChanged() {
    bool btChanged = LoadModSettings();
    WriteDebugLog(L"CMF Buds ModSettingsChanged called (btChanged=%d)", static_cast<int>(btChanged));
    PostDataUpdated();
    if (btChanged) {
        g_btSettingsVersion.fetch_add(1, std::memory_order_release);
        if (g_wakeEvent) SetEvent(g_wakeEvent);
    }
}
