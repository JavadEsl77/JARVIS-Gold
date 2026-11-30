#pragma once

class QWindow;

namespace LinuxWindowIntegration {

// Applies desktop-layer hints under X11. On Wayland the compositor owns
// global placement and stacking, so the regular frameless fallback remains.
void apply(QWindow* window);

// Repairs platform Z-order after shell/compositor changes. Safe to call on
// a slow timer; does not move or resize the widget.
void maintain(QWindow* window);

} // namespace LinuxWindowIntegration

