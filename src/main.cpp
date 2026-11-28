#include <windows.h>

#include "app/widget_app.hpp"

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    jarvis::WidgetApp app(instance);
    return app.Run();
}
