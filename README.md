# J.A.R.V.I.S Gold

Native Windows 11 desktop widget that shows live gold, coin and currency
prices from the **Gold Bot** REST API — a dark, compact, J.A.R.V.I.S-styled
card that lives on the desktop behind normal windows.

Pure C++20 / Win32. No web view, no Electron, no browser.

## Features

- Borderless transparent desktop widget (DirectComposition per-pixel alpha)
- Stays behind all normal windows; visible when you show the desktop (Win+D)
- Draggable by its header; position persisted to `%APPDATA%\JARVISGold\settings.ini`
- Multi-monitor aware (PerMonitorV2 DPI, clamped to nearest monitor)
- System tray icon: refresh now, run-at-startup toggle, exit
- Live data from the Gold Bot API with caching, stale-data indicator,
  exponential-backoff retries and last-update timestamp
- Persian RTL UI (Vazirmatn font, Persian digits) — gold 18k, mesghal,
  international ounce, all coin types, dollar

## Data source

The widget consumes the Gold Bot Cloudflare Worker API (read-only GETs):

| Endpoint | Used for |
|---|---|
| `GET /api/gold?range=24h` | `current.gold18`, `current.mesghal`, `current.ounce`, `changes` (30m/2h/6h/24h), `ohlc` |
| `GET /api/coin?range=24h` | `current.coin`, `coinNim`, `coinRob`, `coinGhadim`, `coinParsian`, `coinArzesh`, `coinHobab`, `ohlc.coin` |
| `GET /api/dollar?range=24h` | `current.price/high/low`, `ohlc` |

Default base URL: `https://telegram-ai-bot.javades755.workers.dev`
(change via `api_base` in settings — see below). No credentials are required
for these endpoints; nothing secret is stored in the binary.

## Project layout

```
src/
  main.cpp                  entry point
  app/                      WidgetApp (window, loop, tray, timers, fetch)
    config.*                INI settings in %APPDATA%\JARVISGold
  api/                      GoldBotApi — WinHTTP client + JSON mapping
  models/                   MarketSnapshot types, JSON cache, fa-IR formatting
  platform/                 Z-order/desktop integration, tray, startup, log
  ui/                       D3D11+D2D+DWrite+DirectComposition renderer
resources/                  app.ico, app.manifest, embedded Vazirmatn font
config/widget.ini           documented default settings template
tests/                      console tests for models/formatting
```

## Build

Prerequisites (already verified on this machine):

- Visual Studio 2022 Build Tools — "Desktop development with C++" workload
- Windows 10/11 SDK (installed by the C++ workload)
- CMake ≥ 3.24 (`winget install Kitware.CMake`)

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Outputs:

- `build/Release/jarvis_gold.exe` — the widget
- `build/Release/jarvis_gold_tests.exe` — unit tests (`ctest --test-dir build -C Release`)

## Run

```
build\Release\jarvis_gold.exe
```

First run centres the widget on the primary monitor and fetches immediately.
Drag it by the top header band; the new position is saved automatically.

## Configuration

Runtime settings live in `%APPDATA%\JARVISGold\settings.ini`:

```ini
[widget]
api_base=https://telegram-ai-bot.javades755.workers.dev
refresh_seconds=300
start_with_windows=0
x=...  y=...  width=...  height=...
has_position=1
```

- `refresh_seconds` — poll interval (30–3600; exponential backoff on errors)
- `api_base` — any compatible Gold Bot deployment
- `start_with_windows` — also togglable from the tray menu (writes the HKCU
  `Run` key; no admin needed)

Market cache: `%APPDATA%\JARVISGold\cache.json` (last good snapshot, shown
as stale data while offline). Log: `%APPDATA%\JARVISGold\jarvis.log`.

## Desktop integration notes

Segah was reviewed for reference; it is a taskbar popover, not a desktop
widget, so its calendar features were not reused. For Z-order, this app uses
the approach recommended for Windows 10/11:

- The window is **top-level** with `WS_EX_NOREDIRECTIONBITMAP` +
  DirectComposition (per-pixel alpha) — *not* `WS_EX_LAYERED`, and **not**
  topmost.
- `EnsureWorkerWExists()` sends the shell `0x052C` message to `Progman` so
  the modern `WorkerW` wallpaper layer exists.
- `SendBehindAllWindows()` walks the top-level Z-order, finds the lowest
  `Progman`/`WorkerW` desktop window and inserts the widget directly above
  it — i.e. below every normal application window but above the wallpaper.
  It re-asserts on a 5 s timer, on `WM_DISPLAYCHANGE`, and on the shell's
  `TaskbarCreated` broadcast (Explorer restart).
- A top-level window cannot go *below* the desktop icons without being
  reparented into `WorkerW`, which breaks DirectComposition alpha. If the
  widget overlaps desktop icons, drag it — icons stay clickable since the
  widget never activates or takes focus (`WS_EX_NOACTIVATE`).

## API integration status

All three endpoints are live and return real data (verified 2026-11-28).
Response schemas are mapped in `src/api/gold_bot_api.cpp` (`MergeGold`,
`MergeCoin`, `MergeDollar`) — they mirror the handlers in
`telegram-ai-bot/apps/backend/src/api/handlers/`. If the API adds fields,
extend the `Merge*` functions; the UI model is deliberately decoupled.
