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
    if (IsKeyPressed(KEY_R)) {
        restart(sim.settings);
        return;
    }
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
        // A fractional tick can be a rounding error below one at high frame rates.
        while (accumulatedTime >= 1.0 - 1e-9) {
            sim.step();
            accumulatedTime = std::max(0.0, accumulatedTime - 1);
            if (sim.discoveredAt == sim.tick)
                break; // Present the threshold before consuming the remaining ticks.
        }
    }
}

void Dashboard::drawStatus() {
    auto metric = [&](float x, string label, string value, Color color) {
        drawLabel(label, x, 10, 15, muted);
        drawLabel(value, x, 32, 21, color, true);
    };
    int threshold = sim.settings.discoveryThreshold;
    string cases = formatCount(threshold) + (threshold == 1 ? " case" : " cases");
    if (sim.discovered()) {
        metric(232, "Discovery threshold", cases, paper);
        metric(448, "Discovered at", formatClock(sim.discoveredAt), violet);
    } else {
        bool possible = sim.counts[Healthy] + sim.counts[Infected] >= threshold;
        metric(232, "Active cases / threshold", formatCount(sim.counts[Infected]) + " / " + cases,
               paper);
        metric(448, "Discovery", possible ? "Pending" : "Unreachable", possible ? muted : coral);
    }
    metric(632, "Simulation time", formatClock(sim.tick), paused || !canClick ? palette[Immune] : mint);
}

void Dashboard::drawControls() {
    const Color mark[] = {mint, coral, violet, mint};
    for (int i = 0; i < 4; ++i)
        DrawCircleV({39.f + (i % 2) * 14, 30.f + (i / 2) * 14}, i == 3 ? 4.5f : 6, mark[i]);
    drawLabel("EpiSim", 74, 13, 34, paper, true);
    drawLine(207, 24, 207, 52, border);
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
    handleZoomControls();
    if (drawButton({406, 85, 142, 34}, "Quadtree grid", cells))
        cells = !cells;
    if (drawButton({558, 85, 146, 34}, "Infection links", links))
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
    shortcut(32, "Click", "Inspect", 43);
    shortcut(199, "Right-click", "Infect", 83);
    shortcut(394, "Space", paused ? "Resume" : "Pause", 51);
    if (selected >= 0)
        shortcut(565, "Esc", "Deselect", 32);
    if (view.zoom > 1)
        shortcut(735, "Shift + drag", "Pan", 98);
}

bool Dashboard::drawDiscoveryThreshold() {
    int immune = draft.population * draft.immunityPercent / 100;
    int maximum = draft.population - immune;
    int& threshold = draft.discoveryThreshold;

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
                threshold = std::stoi(thresholdInput);
            editingThreshold = false;
        }
    }

    if (drawButton({680, 539, 44, 36}, "-") && threshold > 1)
        --threshold;
    if (drawButton({881, 539, 44, 36}, "+") && threshold < maximum)
        ++threshold;
    drawLabel("Discovery threshold", 388, 531, 19);
    int entered = editingThreshold && !thresholdInput.empty() ? std::stoi(thresholdInput) : threshold;
    bool valid = entered >= 1 && entered <= maximum;
    string hint = "Enter 1 to " + formatCount(maximum) + " active cases";
    if (valid && draft.initialCases >= entered)
        hint = "Already met at the start";
    drawLabel(hint, 388, 557, 16, valid ? muted : coral);
    drawPanel(input, editingThreshold ? mint : hovered ? border : ink);
    string value = editingThreshold ? thresholdInput + "|" : formatCount(threshold);
    drawLabel(value, 802, 542, 19, editingThreshold ? ink : valid ? mint : coral, true, .5f);
    return valid;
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
        drawLabel("Both searches use the same positions.", 388, 204, 17, muted);
        drawLabel("Quadtree", 747, 267, 15, mint, true, 1);
        drawLabel("All pairs", 925, 267, 15, paper, true, 1);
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
        if (exhaustive.checks > 0) {
            double saved = 100.0 * (1.0 - double(indexed.checks) / exhaustive.checks);
            drawLabel(formatDecimal(saved) + "% fewer distance checks", 388, 536, 17, muted);
        } else {
            drawLabel("No living pairs to compare", 388, 536, 17, muted);
        }
        if (drawButton({388, 608, 250, 48}, "Measure again"))
            compareSearches();
        if (drawButton({651, 608, 274, 48}, "Back to field", false, true))
            modal = Modal::None;
        return;
    }
    drawLabel("New scenario", 388, 152, 28, paper, true);
    drawLabel("Discovery begins when active cases reach your threshold.", 388, 202, 17, muted);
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
    bool valid = drawDiscoveryThreshold();
    if (drawButton({388, 608, 214, 48}, "Defaults"))
        draft = Settings{};
    if (!valid) {
        drawPanel({615, 608, 310, 48}, border);
        drawLabel("Check threshold", 770, 621, 16, muted, true, .5f);
    } else if (drawButton({615, 608, 310, 48}, "Start simulation", false, true)) {
        restart(draft);
        paused = false;
    }
}
} // namespace epi
