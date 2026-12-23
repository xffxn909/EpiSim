#include "Dashboard.h"
#include <algorithm>

namespace epi {
bool Dashboard::button(Rectangle r, string label, bool active, bool primary) {
    bool over = canClick && CheckCollisionPointRec(mouse, r);
    pointer |= over;
    Color fill = primary  ? (over ? paper : mint)
                 : active ? Color{32, 72, 70, 255}
                 : over   ? border
                          : Color{31, 43, 56, 255};
    box(r, fill);
    text(label, r.x + r.width / 2, r.y + r.height / 2 - 11, 16,
         primary  ? ink
         : active ? mint
                  : paper,
         true, .5f);
    return over && leftPressed;
}

void Dashboard::restart(Settings options) {
    sim = Simulation(options);
    selected = -1;
    tab = 0;
    accumulatedTime = 0;
    modal = Modal::None;
}

void Dashboard::compare() {
    indexed.run(sim.agents, false);
    exhaustive.run(sim.agents, true);
    modal = Modal::Compare;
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
        trails = !trails;
    if (IsKeyPressed(KEY_M))
        reduced = !reduced;
    if (IsKeyPressed(KEY_C))
        compare();
    if (IsKeyPressed(KEY_N)) {
        draft = sim.settings;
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
    text("EpiSim", 74, 13, 34, paper, true);
    line(207, 24, 207, 52, border);
    text("Population lab", 228, 24, 19, muted);
    Color status = paused || !canClick ? palette[Immune] : mint;
    DrawCircleV({587, 38}, 4, status);
    text(paused || !canClick ? "PAUSED" : "LIVE", 600, 28, 15, status, true);
    text(clockLabel(sim.tick), 698, 22, 23, paper, true);
    if (button({808, 18, 118, 40}, paused ? "Play" : "Pause", false, true))
        paused = !paused;
    if (button({936, 18, 88, 40}, "Step")) {
        paused = true;
        sim.step();
    }
    if (button({1034, 18, 100, 40}, "Restart"))
        restart(sim.settings);
    if (button({1144, 18, 144, 40}, "New scenario")) {
        draft = sim.settings;
        modal = Modal::Setup;
    }
    line(0, 76, layoutWidth, 76, border);
    text("Simulation field", 32, 87, 21, paper, true);
    text("Seed " + to_string(sim.settings.seed), 222, 91, 16, muted);
    if (button({476, 85, 124, 34}, "Quadtree", cells))
        cells = !cells;
    if (button({610, 85, 94, 34}, "All links", links))
        links = !links;
    if (button({714, 85, 96, 34}, "Trails", trails && !reduced)) {
        trails = reduced || !trails;
        reduced = false;
    }
    if (button({820, 85, 112, 34}, "Low motion", reduced))
        reduced = !reduced;
    const char* labels[] = {"0.25x", "0.5x", "1x", "2x", "4x"};
    for (int i = 0; i < 5; ++i)
        if (button({644.f + i * 59, 714, 52, 34}, labels[i], i == speedIndex))
            speedIndex = i;
    line(32, 762, 932, 762, border);
    text("Click an agent to inspect    /    Right-click to seed    /    Space to pause    /    Esc to "
         "clear",
         32, 776, 16, muted);
    if (!IsWindowHidden() && GetTime() > 1)
        text(to_string(GetFPS()) + " FPS", 932, 776, 16, mint, true, 1);
}

void Dashboard::drawModal() {
    DrawRectangle(0, 0, 1320, 820, Fade(ink, .84f));
    box({350, 126, 620, 568}, panel, 18);
    if (button({898, 151, 44, 34}, "X")) {
        modal = Modal::None;
        return;
    }
    if (modal == Modal::Compare) {
        text("Search comparison", 388, 152, 28, paper, true);
        text("Same frozen positions. Both searches include pair collection.", 388, 204, 17, muted);
        text("QUADTREE", 747, 267, 15, mint, true, 1);
        text("ALL PAIRS", 925, 267, 15, paper, true, 1);
        auto row = [&](int i, string label, string a, string b) {
            float y = 311.f + i * 58;
            line(388, y - 14, 925, y - 14, border);
            text(label, 388, y, 18, muted);
            text(a, 747, y, 18, mint, true, 1);
            text(b, 925, y, 18, paper, true, 1);
        };
        row(0, "Distance checks", number(indexed.checks), number(exhaustive.checks));
        row(1, "Contacts", number(int(indexed.pairs.size())), number(int(exhaustive.pairs.size())));
        row(2, "Search time (ms)", decimal(indexed.milliseconds, 3),
            decimal(exhaustive.milliseconds, 3));
        bool match = indexed.pairs == exhaustive.pairs;
        text(match ? "Identical contact pairs" : "Contact mismatch", 388, 494, 22, match ? mint : coral,
             true);
        double saved = 100.0 * (1.0 - double(indexed.checks) / std::max(1, exhaustive.checks));
        text(decimal(saved) + "% fewer checks. Timings vary between samples.", 388, 536, 17, muted);
        if (button({388, 608, 250, 48}, "Measure again"))
            compare();
        if (button({651, 608, 274, 48}, "Back to field", false, true))
            modal = Modal::None;
        return;
    }
    text("New scenario", 388, 152, 28, paper, true);
    text("Choose a starting population. Reuse a seed to replay a run.", 388, 202, 17, muted);
    auto adjust = [&](int i, string label, int& value, std::vector<int> choices, string suffix = "") {
        float y = 255.f + i * 62;
        text(label, 388, y + 3, 19, paper);
        auto current = std::find(choices.begin(), choices.end(), value);
        if (button({680, y, 44, 36}, "-") && current != choices.begin())
            value = *std::prev(current);
        if (button({881, y, 44, 36}, "+") && std::next(current) != choices.end())
            value = *std::next(current);
        text(number(value) + suffix, 802, y + 3, 19, mint, true, .5f);
    };
    adjust(0, "Population", draft.population, {100, 200, 400, 600, 1000, 1500, 2000});
    adjust(1, "Initial cases", draft.initialCases, {0, 1, 2, 4, 8, 12, 20, 40});
    adjust(2, "Doctors", draft.doctors, {0, 1, 2, 5, 10, 15, 20});
    adjust(3, "Immune at start", draft.immunityPercent, {0, 5, 10, 15, 20, 30, 40, 50, 60}, "%");
    text("Random seed", 388, 506, 19);
    if (button({680, 503, 44, 36}, "-") && draft.seed > 1)
        --draft.seed;
    if (button({881, 503, 44, 36}, "+") && draft.seed < 9999)
        ++draft.seed;
    text(to_string(draft.seed), 802, 506, 19, mint, true, .5f);
    if (button({388, 608, 214, 48}, "Defaults"))
        draft = Settings{};
    if (button({615, 608, 310, 48}, "Start simulation", false, true)) {
        restart(draft);
        paused = false;
    }
}
} // namespace epi
