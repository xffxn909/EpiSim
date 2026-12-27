#include "ui/Dashboard.h"
#include "rlgl.h"
#include <iostream>
#include <stdexcept>

using namespace epi;

static void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}

// Read the current back buffer before swap, using the window's pixel size.
static void captureFrame(const char* filename) {
    rlDrawRenderBatchActive();
    int width = GetScreenWidth(), height = GetScreenHeight();
    Image frame{rlReadScreenPixels(width, height), width, height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    require(ExportImage(frame, filename), "Could not save frame");
    UnloadImage(frame);
}

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIDDEN);
    InitWindow(1320, 820, "EpiSim UI test");
    Dashboard dashboard;
    dashboard.loadFonts();
    auto render = [&](const char* filename = nullptr, Vector2 cursor = {-1, -1}, bool right = false) {
        BeginDrawing();
        ClearBackground(ink);
        dashboard.draw(cursor, cursor.x >= 0 && !right, right);
        if (filename)
            captureFrame(filename);
        EndDrawing();
    };
    auto click = [&](float x, float y) { render(nullptr, {x, y}); };

    click(860, 35);
    dashboard.update(.05);
    require(dashboard.paused && dashboard.sim.tick == 0, "Pause");
    click(972, 35);
    require(dashboard.sim.tick == 1, "Step");
    click(1070, 35);
    require(dashboard.sim.tick == 0, "Restart");
    click(1200, 35);
    require(dashboard.modal == Modal::Setup, "Setup");
    render("setup.png");
    click(900, 552);
    require(dashboard.draft.discoveryThreshold == 41, "Increase past 40");
    click(690, 552);
    require(dashboard.draft.discoveryThreshold == 40, "Decrease by one");
    auto enterThreshold = [&](const char* digits) {
        click(802, 552);
        require(dashboard.editingThreshold && dashboard.thresholdInput.empty(), "Select threshold");
        dashboard.thresholdInput = digits;
    };
    enterThreshold("9999");
    click(600, 510);
    require(dashboard.draft.discoveryThreshold == 340, "Exclude immune people from maximum");
    click(900, 552);
    require(dashboard.draft.discoveryThreshold == 340, "Upper bound");
    click(900, 438);
    require(dashboard.draft.discoveryThreshold == 320, "Recheck after immunity change");
    click(690, 270);
    require(dashboard.draft.discoveryThreshold == 160, "Recheck after population change");
    enterThreshold("0");
    click(690, 552);
    require(dashboard.draft.discoveryThreshold == 1, "Lower bound");
    click(480, 626);
    require(dashboard.draft.discoveryThreshold == 40, "Restore default");
    click(900, 270);
    enterThreshold("137");
    render("threshold.png");
    click(800, 626);
    require(dashboard.sim.settings.population == 600 && !dashboard.paused, "New scenario");
    require(dashboard.sim.settings.discoveryThreshold == 137 && !dashboard.sim.discovered(),
            "Threshold control");
    int id = 0;
    while (dashboard.sim.agents.at(id).health != Healthy)
        ++id;
    auto p = dashboard.sim.agents[id].position;
    click(p.x + field.x, p.y + field.y);
    require(dashboard.selected == id, "Inspect");
    click(1050, 765);
    require(dashboard.sim.agents[id].health == Infected && dashboard.selected == id, "Seed once");
    click(1120, 100);
    click(1190, 668);
    require(dashboard.sim.bruteForce && dashboard.sim.search.checks == 179700, "All pairs");
    click(1020, 668);
    require(!dashboard.sim.bruteForce, "Back to Quadtree");
    click(860, 100);
    require(dashboard.reduced, "Low motion");
    click(755, 100);
    require(!dashboard.reduced && dashboard.trails, "Enable trails from low motion");
    dashboard.restart({100, 0, 0, 0, 42});
    dashboard.selected = 0;
    dashboard.tab = 2;
    render();
    require(dashboard.descendants == 0, "New selection history");
    dashboard.sim.infect(0);
    dashboard.sim.infect(1, 0);
    render();
    require(dashboard.descendants == 1, "Inspector failed to refresh");
    dashboard.restart({2000, 8, 5, 15, 42});
    for (int i = 0; i < 12; ++i) {
        dashboard.update(1.0 / 60);
        render();
    }
    dashboard.compareSearches();
    require(dashboard.indexed.pairs == dashboard.exhaustive.pairs, "Moving dense field mismatch");
    int frozenTick = dashboard.sim.tick;
    dashboard.update(.1);
    require(dashboard.sim.tick == frozenTick, "Comparison must freeze the scene");
    dashboard.restart(Settings{});
    for (int i = 0; i < 720; ++i)
        dashboard.sim.step();
    dashboard.paused = true;
    require(dashboard.sim.discovered(), "Default discovery");
    render("field.png");
    dashboard.selected = 0;
    dashboard.tab = 2;
    render("doctor.png");
    dashboard.selected = -1;
    dashboard.tab = 0;
    click(510, 100);
    require(dashboard.cells, "Cells");
    click(327, 102);
    require(dashboard.view.zoom == 1.25f, "Zoom in");
    click(220, 102);
    require(dashboard.view.zoom == 1.f, "Zoom out");
    Vector2 anchor{425, 335};
    dashboard.view.zoomAt(anchor, 10);
    Vector2 projected = dashboard.view.toDashboard(anchor);
    require(dashboard.view.zoom == 4 && projected.x == anchor.x && projected.y == anchor.y,
            "Cursor anchor and upper zoom limit");
    dashboard.view.pan({-10000, 10000});
    require(dashboard.view.offset.x == -3 * field.width && dashboard.view.offset.y == 0, "Pan bounds");
    dashboard.view.pan({1250, -750});
    int visible = -1;
    for (int i = 0; i < dashboard.sim.settings.population; ++i) {
        Point position = dashboard.sim.agents[i].position;
        auto point = dashboard.view.toDashboard({field.x + position.x, field.y + position.y});
        if (CheckCollisionPointRec(point, {140, 230, 680, 360})) {
            visible = i;
            click(point.x, point.y);
            break;
        }
    }
    require(visible >= 0 && dashboard.selected == visible, "Pick a person after zoom and pan");
    render("zoom.png");
    click(400, 102);
    require(dashboard.view.zoom == 1 && dashboard.view.offset.x == 0 && dashboard.view.offset.y == 0 &&
                dashboard.sim.tick == 720,
            "Reset view without restarting");
    dashboard.tab = 2;
    dashboard.selected = 0;
    for (int i = 0; i < dashboard.sim.settings.population; ++i)
        if (dashboard.sim.graph.children[i].size() >
            dashboard.sim.graph.children[dashboard.selected].size())
            dashboard.selected = i;
    render("agent.png");
    click(1000, 100);
    click(1090, 770);
    require(dashboard.modal == Modal::Compare && dashboard.indexed.pairs == dashboard.exhaustive.pairs,
            "Comparison");
    render("comparison.png");
    click(760, 630);
    require(dashboard.modal == Modal::None, "Close comparison");
    dashboard.tab = 1;
    SetWindowSize(1000, 640);
    render();
    render("structures.png");
    click(650, 38);
    require(!dashboard.paused, "Resized play button");
    auto start = dashboard.sim.agents[0].position;
    for (int frame = 0; frame < 60; ++frame) {
        dashboard.update(1.0 / 60);
        render();
    }
    require(dashboard.sim.tick == 780 && distanceSquared(start, dashboard.sim.agents[0].position) > 0,
            "Motion");
    for (int i = 0; i < 1800; ++i)
        dashboard.sim.step();
    dashboard.tab = 0;
    render("outcomes.png");
    dashboard.compareSearches();
    require(dashboard.indexed.pairs == dashboard.exhaustive.pairs, "Comparison after deaths");
    dashboard.restart(Settings{});
    require(!dashboard.sim.discovered() && dashboard.sim.counts[Dead] == 0, "Restart clears response");
    dashboard.unloadFonts();
    CloseWindow();
    std::cout << "Controls, resize and 60 animation frames passed\n";
}
