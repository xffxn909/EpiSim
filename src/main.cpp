#include "ui/Dashboard.h"
#include <algorithm>

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1320, 820, "EpiSim | Population lab");
    SetExitKey(KEY_NULL);
    int monitor = GetCurrentMonitor();
    int width = std::min(1320, GetMonitorWidth(monitor) - 72);
    int height = std::min(820, GetMonitorHeight(monitor) - 105);
    SetWindowSize(width, height);
    SetWindowPosition((GetMonitorWidth(monitor) - width) / 2, (GetMonitorHeight(monitor) - height) / 2);
    SetWindowMinSize(880, 550);
    SetTargetFPS(60);

    epi::Dashboard dashboard;
    dashboard.loadFonts();
    while (!WindowShouldClose()) {
        dashboard.update(GetFrameTime());
        BeginDrawing();
        ClearBackground(epi::ink);
        dashboard.draw(GetMousePosition(), IsMouseButtonPressed(MOUSE_BUTTON_LEFT),
                       IsMouseButtonPressed(MOUSE_BUTTON_RIGHT));
        EndDrawing();
    }
    dashboard.unloadFonts();
    CloseWindow();
}
