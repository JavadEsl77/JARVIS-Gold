#pragma once

#include <windows.h>

namespace jarvis {

// Keeps the widget at the very bottom of the application Z-order, directly
// above the desktop window hierarchy (Progman / WorkerW). This makes the
// widget behave like a desktop resident: it never covers normal windows,
// stays visible when the user shows the desktop (Win+D), and re-appears
// after Explorer restarts or display changes.
//
// Implementation notes (researched against the Windows desktop hierarchy):
// - The desktop is composed of top-level "Progman" and "WorkerW" windows.
//   Sending 0x052C to Progman makes Explorer spawn the WorkerW wallpaper
//   layer used by Windows 10/11.
// - A top-level widget cannot sit *below* the desktop icons without being
//   reparented into WorkerW, which is fragile with per-pixel alpha
//   (DirectComposition targets require top-level windows). We therefore
//   keep a top-level DirectComposition window and insert it directly above
//   the lowest desktop window in Z-order. Result: above wallpaper, below
//   every normal application window; desktop icons may overlap it only if
//   the user places the widget on top of them (fixable by dragging).
namespace DesktopZOrder {

// Registers interest in Explorer "TaskbarCreated" (broadcast when the
// shell restarts). Returns the message id to handle in the window proc.
UINT RegisterTaskbarCreatedMessage();

// Moves `window` directly above the lowest desktop window found in the
// current Z-order. Call after creation, on TaskbarCreated, and on a slow
// timer to recover from Z-order drift.
void SendBehindAllWindows(HWND window);

// Ensures the WorkerW wallpaper layer exists (harmless if already there).
void EnsureWorkerWExists();

// Clamps the window rectangle into the nearest monitor's work area so the
// widget is never stranded off-screen after monitor changes.
void ClampToVisibleMonitor(HWND window);

}  // namespace DesktopZOrder

}  // namespace jarvis
