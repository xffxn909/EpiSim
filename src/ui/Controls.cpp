#include "Dashboard.h"
#include <algorithm>
#include <initializer_list>
#include <iterator>

namespace epi {
bool Dashboard::drawButton(Rectangle r, string label, bool active, bool primary) {
    bool over = canClick && CheckCollisionPointRec(mouse, r);
    pointer |= over;
    Color fill = primary  ? (over ? paper : mint)
                 : active ? Color{32, 72, 70, 255}
                 : over   ? border
                          : Color{31, 43, 56, 255};
    drawPanel(r, fill);
    drawLabel(label, r.x + r.width / 2, r.y + r.height / 2 - 11, 16,
              primary  ? ink
              : active ? mint
                       : paper,
              true, .5f);
    return over && leftPressed;
}

void Dashboard::restart(Settings options) {
    bool keepAllPairs = sim.bruteForce;
    sim = Simulation(options);
    if (keepAllPairs) {
        sim.bruteForce = true;
        sim.refreshSearch();
    }
    inspectedId = -1;
    view = {};
    panning = false;
    selected = -1;
    tab = 0;
    accumulatedTime = 0;
    modal = Modal::None;
}

void Dashboard::compareSearches() {
    indexed.run(sim.agents, false);
    exhaustive.run(sim.agents, true);
    modal = Modal::Compare;
}

void Dashboard::toggleTrails() {
    trails = reduced || !trails;
    reduced = false;
}

void Dashboard::update(double seconds) {
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (modal != Modal::None)
            modal = Modal::None;
        else {
            selected = -1;
            tab = 0;
        }
    }
    if (modal != Modal::None)
        return;
    if (IsKeyPressed(KEY_SPACE))
        paused = !paused;
    if (IsKeyPressed(KEY_R))
        restart(sim.settings);
    if (IsKeyPressed(KEY_Q))
        cells = !cells;
    if (IsKeyPressed(KEY_L))
        links = !links;
    if (IsKeyPressed(KEY_T))
        toggleTrails();
    if (IsKeyPressed(KEY_M))
        reduced = !reduced;
    if (IsKeyPressed(KEY_C))
        compareSearches();
    if (IsKeyPressed(KEY_N)) {
        draft = sim.settings;
        editingThreshold = false;
        modal = Modal::Setup;
    }
    if (modal != Modal::None)
        return;
    if (IsKeyPressed(KEY_RIGHT)) {
        paused = true;
        sim.step();
    }
    if (!paused) {
        accumulatedTime += std::min(seconds, .1) * speeds[speedIndex] * ticksPerSecond;
        while (accumulatedTime >= 1) {
            sim.step();
            accumulatedTime -= 1;
        }
    }
}

void Dashboard::drawControls() {
    const Color mark[] = {mint, coral, violet, mint};
    for (int i = 0; i < 4; ++i)
        DrawCircleV({39.f + (i % 2) * 14, 30.f + (i / 2) * 14}, i == 3 ? 4.5f : 6, mark[i]);
    drawLabel("EpiSim", 74, 13, 34, paper, true);
    drawLine(207, 24, 207, 52, border);
    string statusText = sim.discovered() ? "Discovered " + formatSimulationTime(sim.discoveredAt)
                                         : "Discovery " + to_string(sim.counts[Infected]) + " / " +
                                               to_string(sim.settings.discoveryThreshold);
    drawLabel(statusText, 222, 26, 17, sim.discovered() ? violet : muted, true);
    drawLabel(view.zoom > 1 ? "Shift + drag to pan" : "Seed " + to_string(sim.settings.seed), 410, 27,
              16, muted);
    Color status = paused || !canClick ? palette[Immune] : mint;
    DrawCircleV({587, 38}, 4, status);
    drawLabel(paused || !canClick ? "PAUSED" : "LIVE", 600, 28, 15, status, true);
    drawLabel(formatSimulationTime(sim.tick), 698, 22, 23, paper, true);
    if (drawButton({808, 18, 118, 40}, paused ? "Play" : "Pause", false, true))
        paused = !paused;
    if (drawButton({936, 18, 88, 40}, "Step")) {
        paused = true;
        sim.step();
    }
    if (drawButton({1034, 18, 100, 40}, "Restart"))
        restart(sim.settings);
    if (drawButton({1144, 18, 144, 40}, "New scenario")) {
        draft = sim.settings;
        editingThreshold = false;
        modal = Modal::Setup;
    }
    drawLine(0, 76, layoutWidth, 76, border);
    drawLabel("Simulation field", 32, 87, 21, paper, true);
    handleZoomControls();
    if (drawButton({476, 85, 124, 34}, "Quadtree", cells))
        cells = !cells;
    if (drawButton({610, 85, 94, 34}, "All links", links))
        links = !links;
    if (drawButton({714, 85, 96, 34}, "Trails", trails && !reduced))
        toggleTrails();
    if (drawButton({820, 85, 112, 34}, "Low motion", reduced))
        reduced = !reduced;
    const char* labels[] = {"0.25x", "0.5x", "1x", "2x", "4x"};
    for (int i = 0; i < 5; ++i)
        if (drawButton({644.f + i * 59, 714, 52, 34}, labels[i], i == speedIndex))
            speedIndex = i;
    drawLine(32, 762, 932, 762, border);
    auto shortcut = [&](float x, const char* key, const char* action, float gap) {
        drawLabel(key, x, 776, 16, paper, true);
        drawLabel(action, x + gap, 776, 16, muted);
    };
    shortcut(32, "Click", "View person details", 43);
    shortcut(254, "Right-click", "Infect a healthy person", 83);
    shortcut(535, "Space", paused ? "Resume" : "Pause", 51);
    shortcut(694, "Esc", "Deselect person", 32);
    if (!IsWindowHidden() && GetTime() > 1)
        drawLabel(to_string(GetFPS()) + " FPS", 932, 776, 16, mint, true, 1);
}

void Dashboard::drawDiscoveryThreshold() {
    int immune = draft.population * draft.immunityPercent / 100;
    int maximum = draft.population - immune;
    int& threshold = draft.discoveryThreshold;
    threshold = std::min(threshold, maximum);

    Rectangle input{734, 539, 137, 36};
    bool hovered = canClick && CheckCollisionPointRec(mouse, input);
    pointer |= hovered;
    if (hovered && leftPressed) {
        editingThreshold = true;
        thresholdInput.clear();
    }
    if (editingThreshold) {
        for (int key = GetCharPressed(); key != 0; key = GetCharPressed())
            if (key >= '0' && key <= '9' && thresholdInput.size() < 4)
                thresholdInput += char(key);
        if (IsKeyPressed(KEY_BACKSPACE) && !thresholdInput.empty())
            thresholdInput.pop_back();
        if ((leftPressed && !hovered) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
            if (!thresholdInput.empty())
                threshold = std::clamp(std::stoi(thresholdInput), 1, maximum);
            editingThreshold = false;
        }
    }

    if (drawButton({680, 539, 44, 36}, "-") && threshold > 1)
        --threshold;
    if (drawButton({881, 539, 44, 36}, "+") && threshold < maximum)
        ++threshold;
    drawLabel("Discovery threshold", 388, 531, 19);
    drawLabel("Click to type 1 to " + formatCount(maximum) + " cases", 388, 557, 16, muted);
    drawPanel(input, editingThreshold ? mint : hovered ? border : ink);
    string value = editingThreshold ? thresholdInput + "|" : formatCount(threshold);
    drawLabel(value, 802, 542, 19, editingThreshold ? ink : mint, true, .5f);
}

void Dashboard::drawModal() {
    DrawRectangle(0, 0, 1320, 820, Fade(ink, .84f));
    drawPanel({350, 126, 620, 568}, panel, 18);
    if (drawButton({898, 151, 44, 34}, "X")) {
        modal = Modal::None;
        return;
    }
    if (modal == Modal::Compare) {
        drawLabel("Search comparison", 388, 152, 28, paper, true);
        drawLabel("Same frozen positions. Both searches include pair collection.", 388, 204, 17, muted);
        drawLabel("QUADTREE", 747, 267, 15, mint, true, 1);
        drawLabel("ALL PAIRS", 925, 267, 15, paper, true, 1);
        auto row = [&](int i, string label, string a, string b) {
            float y = 311.f + i * 58;
            drawLine(388, y - 14, 925, y - 14, border);
            drawLabel(label, 388, y, 18, muted);
            drawLabel(a, 747, y, 18, mint, true, 1);
            drawLabel(b, 925, y, 18, paper, true, 1);
        };
        row(0, "Distance checks", formatCount(indexed.checks), formatCount(exhaustive.checks));
        row(1, "Contacts", formatCount(int(indexed.pairs.size())),
            formatCount(int(exhaustive.pairs.size())));
        row(2, "Search time (ms)", formatDecimal(indexed.milliseconds, 3),
            formatDecimal(exhaustive.milliseconds, 3));
        bool match = indexed.pairs == exhaustive.pairs;
        drawLabel(match ? "Identical contact pairs" : "Contact mismatch", 388, 494, 22,
                  match ? mint : coral, true);
        double saved = 100.0 * (1.0 - double(indexed.checks) / std::max(1, exhaustive.checks));
        drawLabel(formatDecimal(saved) + "% fewer checks. Timings vary between samples.", 388, 536, 17,
                  muted);
        if (drawButton({388, 608, 250, 48}, "Measure again"))
            compareSearches();
        if (drawButton({651, 608, 274, 48}, "Back to field", false, true))
            modal = Modal::None;
        return;
    }
    drawLabel("New scenario", 388, 152, 28, paper, true);
    drawLabel("Choose a starting population. Reuse a seed to replay a run.", 388, 202, 17, muted);
    auto adjust = [&](int i, string label, int& value, std::initializer_list<int> choices,
                      string suffix = "") {
        float y = 249.f + i * 58;
        drawLabel(label, 388, y + 3, 19, paper);
        auto current = std::find(choices.begin(), choices.end(), value);
        if (drawButton({680, y, 44, 36}, "-") && current != choices.begin())
            value = *std::prev(current);
        if (drawButton({881, y, 44, 36}, "+") && current != choices.end() &&
            std::next(current) != choices.end())
            value = *std::next(current);
        drawLabel(formatCount(value) + suffix, 802, y + 3, 19, mint, true, .5f);
    };
    adjust(0, "Population", draft.population, {100, 200, 400, 600, 1000, 1500, 2000});
    adjust(1, "Initial cases", draft.initialCases, {0, 1, 2, 4, 8, 12, 20, 40});
    adjust(2, "Doctors", draft.doctors, {0, 1, 2, 5, 10, 15, 20});
    adjust(3, "Immune at start", draft.immunityPercent, {0, 5, 10, 15, 20, 30, 40, 50, 60}, "%");
    drawLabel("Random seed", 388, 484, 19);
    if (drawButton({680, 481, 44, 36}, "-") && draft.seed > 1)
        --draft.seed;
    if (drawButton({881, 481, 44, 36}, "+") && draft.seed < 9999)
        ++draft.seed;
    drawLabel(to_string(draft.seed), 802, 484, 19, mint, true, .5f);
    drawDiscoveryThreshold();
    if (drawButton({388, 608, 214, 48}, "Defaults"))
        draft = Settings{};
    if (drawButton({615, 608, 310, 48}, "Start simulation", false, true)) {
        restart(draft);
        paused = false;
    }
}
} // namespace epi
