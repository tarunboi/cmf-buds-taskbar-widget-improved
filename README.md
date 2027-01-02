# CMF Buds Pro 2 Taskbar Battery Widget (Improved)

An optimized, strictly connected-only [Windhawk](https://windhawk.net/) mod that displays battery levels and ANC controls for **CMF Buds Pro 2** directly on the Windows 11/10 taskbar with a minimalist Nothing OS aesthetic.

- **Author (this improved version):** Tarun Soni ([@tarunboi](https://github.com/tarunboi)) — *AI-assisted optimization*
- **Based on:** [D1verlin/windhawk-cmf-buds-pro-2](https://github.com/D1verlin/windhawk-cmf-buds-pro-2) (original mod ID `cmf-buds-taskbar-widget`, MIT License)
- **Version:** `1.4.4`
- **Target Process:** `explorer.exe` (`x86-64`)

> **License Note:** This repository preserves the original MIT License notice verbatim and adds a separate copyright line for the v1.3.0–v1.4.4 modifications. Official Nothing OS fonts (`Ndot 57`, `NType 82`) and product renders belong to **Nothing Technology Limited / CMF** and are not bundled here.

---

## Improvement Notes

### `v1.4.4` — Stability Crash Fix, Auto-Hide Taskbar Rise Fix & ANC Dot Fix
- **Fixes `explorer.exe` crash (`0x40000015` in `libc++.whl`)**: Replaced global `std::thread`, `std::mutex`, and `std::shared_mutex` with native Win32 `HANDLE` (`CreateThread`) and `SRWLOCK` (zero `atexit` destructors, preventing `std::thread::~thread()` → `std::terminate()` when transient login `explorer.exe` processes exit via `ExitProcess`).
- **Shell-only initialization**: Only the single `explorer.exe` process owning `Shell_TrayWnd` launches UI and Bluetooth threads (non-blocking `Wh_ModInit()` + `try`/`catch` thread wrappers).
- **Auto-hide taskbar rise fix**: Skips `IsZoomed()` maximized windows in `IsFullScreenBlockingTaskbar()` (when `ABS_AUTOHIDE` is ON, `rcWork == rcMonitor`, so maximized apps previously fooled the fullscreen check until clicking the taskbar), and keeps the pill visible whenever the auto-hide taskbar itself is raised.
- **ANC active-dot fix**: Parses `0x401E` / `0xE003` payloads as 3-byte `(type, value, 0)` TLV records for `type == 0x01` (handling `[01 <mode> 00 02 01 00]`, `[01 <mode> 00]`, and legacy `[02 01 00 01 <mode> 00]`), waits `300 ms` before `0xC01E` read-back, and ignores unrecognized mode bytes instead of snapping back to `ANC`.

### `v1.4.3` — Persistent Case Battery & Last-Updated Timestamps
- **Preserves last-known case battery**: Saves the last valid `0..100%` case battery reading and its 64-bit timestamp using Windhawk storage (`Wh_SetIntValue` / `Wh_SetStringValue`), so the percentage stays available even after closing the case lid or reconnecting.
- **Startup case retry**: Schedules one non-blocking follow-up `0xC007` query `1.5s` after connecting if the initial frame omitted `0x04` while the case MCU was waking up.
- **Shown in the flyout (not taskbar pill)**: Displays Left & Right earbuds only in the compact taskbar pill, and shows the live or last-known case battery (slightly dimmed when cached) in the flyout's `CASE` column.
- **Timestamp display**: Adds `LIVE · HH:MM` / `LAST · HH:MM` under the `CASE` column and a full-width `UPDATED HH:MM (JUST NOW / Nm AGO)` line in the flyout (refreshed once per minute while open; flyout height bumped to `348` DIP for clean spacing).

### `v1.4.1` — Translucent Dark Pill Background & 1s Flyout Leave Delay
- **Readable black pill background**: Draws a rounded dark pill (`#000000`, default **`75%` opacity** via new `pillBgOpacity` setting) with a subtle 1 px inner border so earbud icons and percentages stay readable even over bright windows or text behind the taskbar.
- **Independent flyout lifecycle**: Auto-hiding/sliding the taskbar now hides only the pill (`HidePill(false)`) and no longer dismisses the open controls flyout.
- **1-second cursor-leave close delay**: Tracks cursor position with `IDT_FLYOUT_HOVER_TIMER` (100 ms, active only while the flyout is open) so the flyout stays open while your cursor is over it or the pill and closes **1 second** after the cursor leaves both.

### `v1.4.0` — Real-Time Taskbar Auto-Hide Sync
- **Instant taskbar tracking (`SetWinEventHook`)**: Hooks `EVENT_OBJECT_LOCATIONCHANGE`, `EVENT_OBJECT_SHOW`, and `EVENT_OBJECT_HIDE` strictly on `Shell_TrayWnd`'s thread (0% CPU when the taskbar is stationary; automatically unhooked while disconnected or disabled).
- **Smooth 60 FPS slide sync**: Arms a temporary 16 ms burst timer (`IDT_TASKBAR_SYNC_TIMER`) only while the taskbar is moving and automatically stops it ~250 ms after the taskbar settles.
- **Zero-redraw edge clipping**: Separates bitmap rendering (`RenderPillBitmap`) from presentation (`PresentPillWindow`), cropping via `UpdateLayeredWindow` (`ptSrc`/`sz`) against the primary monitor bounds so the widget smoothly rises and tucks under the screen edge with the taskbar without bleeding onto secondary monitors or re-running Direct2D on slide frames.
- **Auto-hide sliver & flyout sync**: Detects when the taskbar is slid off-edge (`<= 6px` visible sliver), hides both the pill and flyout cleanly, and closes the flyout if the taskbar drops below half height.
- **Cached Widgets bounds**: Skips `EnumChildWindows` on 60 FPS slide frames and only refreshes when the taskbar's horizontal bounds change or on the 1s tick.

### `v1.3.0` — Connected-Only Visibility & Performance Overhaul

### 1. Strictly Visible Only When Connected
- **Centralized visibility rules (`ShouldRunTaskbarTimer` / `ShouldShowTaskbarPill`)**: Enforces `showTaskbarPill`, a valid non-fullscreen taskbar, active Bluetooth connection, and real battery data (`hasData`). Previously, `showTaskbarPill` was loaded but never checked, and boolean settings were read with `Wh_GetStringSetting`.
- **Fast Bluetooth ACL link-state monitoring**: Dynamically loads `bthprops.cpl` (`BluetoothGetDeviceInfo`) on the worker thread.
  - When disconnected, stops spamming 10-second RFCOMM `connect()` retries every 3.5 seconds (zero radio paging).
  - When connected, checks OS link state every 2 seconds to catch silent disconnects (e.g., earbuds placed in case / lid closed / disconnected in Windows Settings) without waiting for the next poll.
- **Heartbeat timeout fallback**: Tracks battery poll replies (`5s` timeout + `1` retry) so half-open RFCOMM links disconnect cleanly even if `bthprops.cpl` is unavailable.
- **No stale readings**: Calls `ResetConnectionStateLocked()` on disconnect to wipe old battery, charging, and ANC values, and hides both the taskbar pill and the controls flyout immediately (resetting hover/press states).
- **Absent-bud filtering**: Ignores battery readings `> 100` (e.g., `0x7F` / `127` reported by firmware when an earbud is absent) instead of displaying `127%`.

### 2. Performance, CPU & Thread-Safety Optimizations
- **Event-driven RFCOMM I/O (`WSAEventSelect` + `WSAWaitForMultipleEvents`)**: Replaces the 20 Hz `Sleep(50)` + blocking `1.5s recv()` loop and 10-second blocking `select()` on connect. Achieves ~0% idle CPU, instant wakeup on `FD_READ`/`FD_CLOSE`, instant ANC/sync commands, and fast mod unload.
- **UI thread never blocks on Bluetooth `send()`**: ANC switches and manual sync requests pass through atomics (`g_pendingAncMode`, `g_forceSyncRequested`) to the worker thread, fixing concurrent `send()` and `g_opId` data races.
- **Stops UI timer while hidden/disconnected**: Kills `IDT_UI_TICK_TIMER` whenever the widget cannot be visible, removing unnecessary 1 Hz wakeups when earbuds are offline.
- **Coalesced UI notifications**: Posts `WM_APP_DATA_UPDATED` only when visible state (battery, charging, ANC, or connection state) actually changes.
- **Live settings updates**: `Wh_ModSettingsChanged()` only wakes the Bluetooth worker when `deviceMac` or `pollIntervalSec` changes; MAC changes trigger reconnect and poll interval updates apply live.
- **Race-free window handle access**: Stores `g_hTrayWnd` in `std::atomic<HWND>` and snapshots `g_settings`/`g_state` under shared locks before positioning/rendering (fixing the unlocked read of `g_state.batteryCase`).

### 3. Rendering, GDI & Taskbar Positioning Fixes
- **Fixes GDI DIB leak**: Restores `g_hPillOldBmp` before calling `DeleteObject(g_hPillDIB)`. Previously, deleting the selected bitmap silently failed on resize/reload.
- **Caches DirectWrite formats & Direct2D brushes**: Creates `IDWriteTextFormat` objects once per UI thread and solid-color brushes once per render target instead of recreating them on every paint.
- **Independent resource teardown**: Splits `DiscardPillResources()` and `DiscardFlyoutResources()` so a reset on one window does not wipe the other's GPU bitmaps.
- **No disk I/O on flyout open**: Removed `ReloadAssets()` from `ToggleFlyout()`. Explicit **Reconnect & Sync** actions still reload PNG assets from disk.
- **Handles `D2DERR_RECREATE_TARGET`**: Checks `EndDraw()` return values in both render paths to recover cleanly after GPU resets, sleep/wake, or RDP reconnects.
- **Fixes Windows Widgets auto-avoidance bug**: Fixes the `EnumChildWindows` callback that previously mutated `rcTaskbar.right` instead of tracking `widgetsRight`.
- **Dynamic `tray_left` positioning**: Finds `TrayNotifyWnd` dynamically instead of assuming a fixed 240 px tray offset.
- **Zero wasted `SetWindowPos` / redraws**: Walks `GW_HWNDPREV` before re-asserting `HWND_TOPMOST`, skips re-rendering on steady timer ticks, sizes before revealing (eliminates 1-frame flash), and prevents clipping of `100%⚡` (`DWRITE_WORD_WRAPPING_NO_WRAP` + charging-aware slot width).
- **Clean input handling**: Adds `WM_CAPTURECHANGED`, resets hover/press states on hide, and posts `WM_NULL` after `TrackPopupMenu`.

### 4. Protocol, Registry & Logging Hardening
- **Frame validation**: Verifies `0x55 0x60` magic header, payload length (`<= 512`), and CRC-16/MODBUS on incoming frames using a cursor-based parser with a 4 KB flood guard.
- **Reliable non-blocking `SendRfcommPacket`**: Handles partial writes and `WSAEWOULDBLOCK` cleanly within a 500 ms budget.
- **Cleaner registry auto-detect**: Uses `RegEnumKeyExW`, decodes UTF-8 device names properly via `MultiByteToWideChar`, trims `deviceMac`, and removes the hardcoded fallback MAC.
- **Opt-in bounded disk logging**: Adds `enableDebugLog` (default `false`), mutex-guards file writes, and truncates `%TEMP%\cmf-buds-widget.log` above 512 KB.
- **Complete headers & link flags**: Adds missing standard headers (`<algorithm>`, `<atomic>`, `<cstdarg>`, `<cstddef>`, `<cstdio>`, `<cwchar>`, `<cwctype>`) and `-ladvapi32`.

> **Note on custom fonts:** `AddFontResourceExW(..., FR_PRIVATE, ...)` registers fonts for GDI rather than DirectWrite's shared system font collection. If `Ndot 57` or `NType 82` are not installed system-wide, DirectWrite falls back to a system font (e.g. `Segoe UI Variable Text`).

---

## Settings

Settings labels in the `.wh.cpp` header are kept in Russian to match the original mod UI:

| Key | Default | Description |
| --- | --- | --- |
| `showTaskbarPill` | `true` | Enable or disable the taskbar widget and flyout. |
| `pillPosition` | `left_auto` | `left_auto` (avoids Windows Widgets), `left_fixed`, or `tray_left` (left of `TrayNotifyWnd`). |
| `pillLeftOffset` | `16` | Horizontal offset in pixels from taskbar edge, Widgets, or system tray. |
| `pillYOffset` | `0` | Vertical fine-tuning offset in pixels (`-` up, `+` down). |
| `hideWhenDisconnected` | `true` | Show the widget only when earbuds are connected and reporting data; hides pill and flyout on disconnect. |
| `showCaseBattery` | `true` | Show charging case battery in the flyout menu (taskbar pill shows L and R only). |
| `pillBgOpacity` | `75` | Black pill background opacity in percent (`0` = transparent, `75` = default, `100` = solid black). |
| `deviceMac` | `auto` | `auto` to detect paired CMF/Nothing buds from the registry, or an explicit MAC address. |
| `pollIntervalSec` | `30` | Background battery/ANC poll interval in seconds (clamped to `5..3600`). |
| `enableDebugLog` | `false` | Write diagnostic logs to `%TEMP%\cmf-buds-widget.log` (capped at 512 KB). |

---

## Installation (Windhawk)

1. Open **Windhawk** -> **Create a new mod**.
2. Replace the template code with [`cmf-buds-taskbar-widget.wh.cpp`](cmf-buds-taskbar-widget.wh.cpp).
3. *(Optional, for earbud icons & Nothing typography)* Copy the image and font assets from the upstream repo's `Assets/` folder (or your own assets) into `%ProgramData%\Windhawk\Assets\CMFBuds\`:
   - `espeon_white_left.png`
   - `espeon_white_right.png`
   - `espeon_case.png`
   - `Fonts\ndot_57.otf` *(install system-wide for DirectWrite)*
   - `Fonts\ntype82_regular.otf` *(install system-wide for DirectWrite)*
4. Click **Compile Mod** and **Save**.
5. In the mod's **Settings** tab, confirm **`hideWhenDisconnected`** (*"Показывать только при подключении"*) is enabled.

---

## Credits & License

- Original project: [D1verlin/windhawk-cmf-buds-pro-2](https://github.com/D1verlin/windhawk-cmf-buds-pro-2)
- v1.3.0 improvements & maintenance: **Tarun Soni** ([@tarunboi](https://github.com/tarunboi)), AI-assisted
- Licensed under the [MIT License](LICENSE).
- Product renders and Nothing OS typography remain the property of **Nothing Technology Limited / CMF**.
