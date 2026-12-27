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

static void testClocks() {
    require(formatClock(0) == "00:00.00" && formatClock(1) == "00:00.02", "Single tick");
    require(formatClock(54) == "00:00.90" && formatClock(198) == "00:03.30", "Fractional times");
    require(formatClock(3599) == "00:59.98" && formatClock(3600) == "01:00.00", "Minute rollover");
    Dashboard clock;
    for (int fps : {20, 30, 60, 75, 90, 120, 144, 165, 240}) {
        clock.restart({100, 0, 0, 0, 42});
        for (int frame = 0; frame < fps; ++frame)
            clock.update(1.0 / fps);
        require(clock.sim.tick == ticksPerSecond, "Frame rate changed clock");
    }
    int expected = -1;
    for (int speed = 0; speed < 5; ++speed) {
        clock.speedIndex = speed;
        clock.restart({});
        int frames = 0;
        while (!clock.sim.discovered() && frames < 2000) {
            clock.update(1.0 / 20);
            ++frames;
        }
        require(clock.sim.discovered() && clock.sim.tick == clock.sim.discoveredAt,
                "Skipped the discovery frame");
        require(clock.sim.counts[Infected] == 40, "First visible count must match threshold");
        if (speed == 0)
            expected = clock.sim.tick;
        require(clock.sim.tick == expected, "Speed changed discovery time");
        clock.paused = true;
        clock.update(.1);
        require(clock.sim.tick == expected, "Paused discovery moved");
        clock.paused = false;
        clock.update(0);
        require(clock.sim.tick == int(frames * speeds[speed] * 3), "Lost time on discovery frame");
    }
    std::cout << "Clock precision, nine frame rates and all five speeds passed at tick " << expected
              << "\n";
}

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIDDEN);
    InitWindow(1320, 820, "EpiSim UI test");
    testClocks();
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

    render("before-discovery.png");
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
    click(800, 626);
    require(dashboard.modal == Modal::Setup && dashboard.draft.discoveryThreshold == 9999,
            "Do not silently clamp an invalid threshold");
    render("invalid-threshold.png");
    enterThreshold("340");
    click(900, 552);
    require(dashboard.draft.discoveryThreshold == 340, "Upper bound");
    click(900, 438);
    click(690, 270);
    click(800, 626);
    require(dashboard.modal == Modal::Setup && dashboard.draft.discoveryThreshold == 340,
            "Changing population or immunity must not silently change discovery");
    enterThreshold("0");
    click(800, 626);
    require(dashboard.modal == Modal::Setup, "Reject zero");
    click(900, 552);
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
    dashboard.restart({100, 0, 0, 0, 42, 1});
    dashboard.paused = true;
    click(972, 35);
    Point first = dashboard.sim.agents[0].position;
    render("manual-discovery.png", {field.x + first.x, field.y + first.y}, true);
    require(dashboard.sim.discoveredAt == 1 && dashboard.sim.counts[Infected] == 1,
            "Right-click discovery");
    click(1070, 35);
    require(!dashboard.sim.discovered() && dashboard.sim.settings.discoveryThreshold == 1,
            "Restart should keep the chosen value and clear discovery");
    dashboard.paused = false;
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
    while (!dashboard.sim.discovered() && dashboard.sim.tick < 720)
        dashboard.sim.step();
    render("discovery.png");
    while (dashboard.sim.tick < 720)
        dashboard.sim.step();
    dashboard.paused = true;
    require(dashboard.sim.discovered(), "Default discovery");
    render("field.png");
    dashboard.selected = 0;
    dashboard.tab = 2;
    render("doctor.png");
    dashboard.selected = -1;
    dashboard.tab = 0;
    click(635, 100);
    require(dashboard.links, "Infection links on");
    click(635, 100);
    require(!dashboard.links, "Infection links off");
    click(510, 100);
    require(dashboard.cells, "Cells");
    click(174, 102);
    require(dashboard.view.zoom == 1.25f, "Zoom in");
    click(52, 102);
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
    click(250, 102);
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
    SetWindowSize(880, 550);
    dashboard.restart({2000, 0, 0, 0, 42, 2000});
    render();
    render("small.png");
    dashboard.restart({100, 8, 5, 15, 42, 5});
    render("initial-discovery.png");
    require(dashboard.sim.discoveredAt == 0 && dashboard.sim.counts[Infected] == 8,
            "Above the threshold at start");
    dashboard.restart({100, 0, 0, 0, 42, 100});
    for (int i = 0; i < 99; ++i) {
        dashboard.sim.agents[i].position = {100, 100};
        dashboard.sim.agents[i].velocity = {};
        dashboard.sim.infect(i);
    }
    dashboard.sim.agents[99].position = {800, 500};
    dashboard.sim.agents[99].velocity = {};
    for (int i = 0; i < Simulation::riskInterval; ++i)
        dashboard.sim.step();
    require(!dashboard.sim.discovered() && dashboard.sim.counts[Dead] > 0, "Unreachable target");
    render("unreachable.png");
    dashboard.unloadFonts();
    CloseWindow();
    std::cout << "Controls, resize and 60 animation frames passed\n";
}
