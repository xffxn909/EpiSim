#include "Dashboard.h"
#include <algorithm>
#include <bitset>
#include <cstdio>

namespace epi {
string number(int value) {
    string digits = to_string(value);
    for (int i = int(digits.size()) - 3; i > 0; i -= 3)
        digits.insert(i, ",");
    return digits;
}

string decimal(double value, int digits) {
    char buffer[48];
    std::snprintf(buffer, sizeof buffer, "%.*f", digits, value);
    return buffer;
}

string clockLabel(int ticks) {
    int seconds = ticks / ticksPerSecond;
    char buffer[48];
    std::snprintf(buffer, sizeof buffer, "%02d:%02d", seconds / 60, seconds % 60);
    return buffer;
}

void box(Rectangle rect, Color color, float radius) {
    DrawRectangleRounded(rect, 2 * radius / std::min(rect.width, rect.height), 8, color);
}

void line(float x, float y, float endX, float endY, Color color, float width) {
    DrawLineEx({x, y}, {endX, endY}, width, color);
}

void Dashboard::loadFonts() {
    auto readFont = [](const char* path) {
        if (!FileExists(path))
            return GetFontDefault();
        Font font = LoadFontEx(path, 48, nullptr, 0);
        GenTextureMipmaps(&font.texture);
        SetTextureFilter(font.texture, TEXTURE_FILTER_TRILINEAR);
        return font;
    };
#ifdef _WIN32
    regular = readFont("C:/Windows/Fonts/segoeui.ttf");
    bold = readFont("C:/Windows/Fonts/segoeuib.ttf");
#elif defined(__APPLE__)
    regular = readFont("/System/Library/Fonts/Supplemental/Arial.ttf");
    bold = readFont("/System/Library/Fonts/Supplemental/Arial Bold.ttf");
#else
    regular = readFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
    bold = readFont("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf");
#endif
}
void Dashboard::unloadFonts() {
    UnloadFont(regular);
    UnloadFont(bold);
}

void Dashboard::text(string label, float x, float y, float size, Color color, bool strong, float align) {
    Font font = strong ? bold : regular;
    if (align)
        x -= align * MeasureTextEx(font, label.c_str(), size * 1.08f, 0).x;
    DrawTextEx(font, label.c_str(), {x, y + size * .12f}, size * 1.08f, 0, color);
}

void Dashboard::drawTrend() {
    text("Population history", 964, 406, 20, paper, true);
    text("60 s", 1288, 410, 16, muted, false, 1);
    const auto& history = sim.history;
    for (int i = 0; i < 4; ++i)
        line(965, 450.f + i * 33, 1288, 450.f + i * 33, border);
    for (int state = 0; state < 4; ++state) {
        Vector2 previous{};
        for (int i = 0; i < history.size; ++i) {
            Vector2 p{965 + 323.f * i / (history.capacity - 1),
                      549 - 99.f * history.at(i)[state] / sim.settings.population};
            if (i)
                DrawLineEx(previous, p, 2, palette[state]);
            previous = p;
        }
        DrawCircleV(previous, 3, palette[state]);
    }
    text(clockLabel(std::max(0, (sim.tick / 30 - 120) * 30)), 964, 555, 15, muted);
    text(clockLabel(std::max(120, sim.tick / 30) * 30), 1288, 555, 15, muted, false, 1);
}

void Dashboard::drawInspector() {
    if (selected < 0) {
        text("Inspect an agent", 964, 170, 23, paper, true);
        text("Click a particle in the field.", 964, 213, 18, muted);
        text("Pause or step for a closer look.", 964, 242, 18, muted);
        return;
    }
    auto& agent = sim.agents[selected];
    int root = selected;
    while (sim.agents[root].parent >= 0)
        root = sim.agents[root].parent;
    text("Agent #" + to_string(selected + 1), 964, 157, 26, paper, true);
    text(names[agent.health], 1288, 163, 19, palette[agent.health], true, 1);
    text("TRAIT BYTE", 964, 218, 15, muted, true);
    string bits = std::bitset<8>(agent.traits).to_string();
    for (int i = 0; i < 8; ++i) {
        float x = 964 + i * 41.f;
        box({x, 250, 35, 39}, bits[i] == '1' ? mint : border);
        text(bits.substr(i, 1), x + 17, 256, 21, bits[i] == '1' ? ink : paper, true, .5f);
    }
    auto row = [&](float y, string label, string value) {
        text(label, 964, y, 17, muted);
        text(value, 1288, y, 17, paper, true, 1);
    };
    row(313, "Role", agent.isDoctor() ? "Doctor" : "Resident");
    row(350, "Speed level", to_string(agent.speedLevel() + 1) + " / 4");
    const char* turns[] = {"Straight", "Gentle", "Curved", "Winding"};
    row(387, "Movement", string(turns[agent.movementStyle()]) + (agent.staysHome() ? " / slow" : ""));
    row(424, "Priority flag", agent.priority() ? "On" : "Off");
    line(964, 472, 1288, 472, border);
    text("Transmission history", 964, 494, 21, paper, true);
    row(543, "Parent",
        agent.parent < 0 ? (agent.infectedAt >= 0 ? "Seed" : "None")
                         : "#" + to_string(agent.parent + 1));
    row(583, "Generation (BFS)",
        agent.infectedAt < 0 ? "-" : to_string(sim.graph.generation(selected, root)));
    row(623, "Children", to_string(sim.graph.children[selected].size()));
    row(663, "Descendants (DFS)", to_string(sim.graph.countDescendants(selected)));
    if (agent.health == Healthy) {
        if (button({964, 744, 324, 48}, "Seed this agent", false, true))
            sim.infect(selected);
    } else if (button({964, 744, 324, 48}, "Clear selection")) {
        selected = -1;
        tab = 0;
    }
}

void Dashboard::drawStructures() {
    auto row = [&](float y, string label, string value) {
        text(label, 964, y, 17, muted);
        text(value, 1288, y, 17, paper, true, 1);
    };
    text("Contact groups", 964, 160, 22, paper, true);
    text("Union-Find  /  all past contacts", 964, 196, 16, mint);
    row(240, "Groups", number(sim.groups.count));
    row(277, "Largest group", number(sim.groups.largest));
    row(314, "Current pairs", number(int(sim.search.pairs.size())));
    line(964, 359, 1288, 359, border);
    text("Event queues", 964, 378, 22, paper, true);
    row(426, "Recovery heap entries", number(sim.recoveries.size()));
    row(463, "Next event", sim.recoveries.empty() ? "-" : clockLabel(sim.recoveries.top().due));
    row(500, "Next request", sim.requests.empty() ? "-" : "#" + to_string(sim.requests.top().id + 1));
    row(537, "Assignments", number(sim.assisted));
    line(964, 580, 1288, 580, border);
    text("Contact search", 964, 602, 22, paper, true);
    bool useTree = button({964, 652, 156, 40}, "Quadtree", !sim.bruteForce);
    bool usePairs = button({1130, 652, 158, 40}, "All pairs", sim.bruteForce);
    if (useTree || usePairs) {
        sim.bruteForce = usePairs;
        sim.refreshSearch();
    }
    row(705, "Distance checks", number(sim.search.checks));
    if (button({964, 750, 324, 42}, "Compare searches"))
        compare();
}

void Dashboard::drawSidebar() {
    line(948, 76, 948, 820, border);
    const char* tabs[] = {"Overview", "Structures", "Agent"};
    for (int i = 0; i < 3; ++i)
        if (button({964.f + i * 110, 89, 104, 38}, tabs[i], tab == i))
            tab = i;
    if (tab == 2)
        return drawInspector();
    if (tab == 1)
        return drawStructures();
    text(number(sim.settings.population), 964, 143, 36, paper, true);
    text("agents", 1288, 159, 18, muted, false, 1);
    float start = 964;
    for (int i = 0; i < 4; ++i) {
        float fraction = float(sim.counts[i]) / sim.settings.population;
        float width = fraction * 324;
        if (width > 0)
            DrawRectangleRec({start, 198, width, 7}, palette[i]);
        start += width;
        float y = 223.f + i * 33;
        symbol({973, y + 11}, Health(i), 5);
        text(names[i], 990, y, 18);
        text(number(sim.counts[i]), 1196, y, 18, paper, true, 1);
        text(decimal(100 * fraction) + "%", 1288, y, 16, muted, false, 1);
    }
    text(to_string(sim.settings.doctors) + " doctors in population", 964, 361, 17, violet);
    line(964, 393, 1288, 393, border);
    drawTrend();
    line(964, 592, 1288, 592, border);
    text(sim.bruteForce ? "All pairs" : "Quadtree search", 964, 608, 21, paper, true);
    text(decimal(sim.search.milliseconds, 2) + " ms", 1288, 611, 17, mint, true, 1);
    text("Distance checks", 964, 653, 18, muted);
    text(number(sim.search.checks), 1288, 653, 18, paper, true, 1);
    text("Contact pairs", 964, 691, 18, muted);
    text(number(int(sim.search.pairs.size())), 1288, 691, 18, paper, true, 1);
    if (button({964, 750, 324, 42}, "Compare searches"))
        compare();
}

void Dashboard::draw(Vector2 cursor, bool leftClick, bool rightClick) {
    leftPressed = leftClick;
    rightPressed = rightClick;
    scale = std::min(GetScreenWidth() / layoutWidth, GetScreenHeight() / layoutHeight);
    if (scale <= 0)
        return;
    Camera2D camera{};
    camera.zoom = scale;
    camera.offset = {(GetScreenWidth() - layoutWidth * scale) / 2,
                     (GetScreenHeight() - layoutHeight * scale) / 2};
    mouse = GetScreenToWorld2D(cursor, camera);
    pointer = false;
    canClick = modal == Modal::None;
    BeginMode2D(camera);
    drawControls();
    drawField();
    drawSidebar();
    if (modal != Modal::None) {
        bool openedThisFrame = canClick;
        canClick = !openedThisFrame;
        drawModal();
    }
    EndMode2D();
    SetMouseCursor(pointer ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
}
} // namespace epi
