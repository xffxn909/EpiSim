#include "Dashboard.h"
#include <algorithm>
#include <bitset>
#include <cstdio>

namespace epi {
string formatCount(int value) {
    string digits = to_string(value);
    for (int i = int(digits.size()) - 3; i > 0; i -= 3)
        digits.insert(i, ",");
    return digits;
}

string formatDecimal(double value, int digits) {
    char buffer[48];
    std::snprintf(buffer, sizeof buffer, "%.*f", digits, value);
    return buffer;
}

string formatSimulationTime(int ticks) {
    int seconds = ticks / ticksPerSecond;
    char buffer[48];
    std::snprintf(buffer, sizeof buffer, "%02d:%02d", seconds / 60, seconds % 60);
    return buffer;
}

string formatClock(int ticks) {
    int fraction = (ticks % ticksPerSecond * 100 + ticksPerSecond / 2) / ticksPerSecond;
    return formatSimulationTime(ticks) + (fraction < 10 ? ".0" : ".") + to_string(fraction);
}

void drawPanel(Rectangle rect, Color color, float radius) {
    DrawRectangleRounded(rect, 2 * radius / std::min(rect.width, rect.height), 8, color);
}

void drawLine(float x, float y, float endX, float endY, Color color, float width) {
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

void Dashboard::drawLabel(string label, float x, float y, float size, Color color, bool strong,
                          float align) {
    Font font = strong ? bold : regular;
    if (align)
        x -= align * MeasureTextEx(font, label.c_str(), size * 1.08f, 0).x;
    DrawTextEx(font, label.c_str(), {x, y + size * .12f}, size * 1.08f, 0, color);
}

void Dashboard::drawTrend() {
    drawLabel("Population history", 964, 406, 22, paper, true);
    const auto& history = sim.history;
    for (int i = 0; i < 4; ++i)
        drawLine(965, 450.f + i * 33, 1288, 450.f + i * 33, border);
    for (int state = 0; state <= Dead; ++state) {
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
    int start = std::max(0, (sim.tick / 30 - 120) * 30);
    if (sim.discoveredAt >= start) {
        float x = 965 + 323.f * (sim.discoveredAt - start) / (60 * ticksPerSecond);
        drawLine(x, 450, x, 549, Fade(violet, .8f), 1.5f);
    }
    drawLabel(formatSimulationTime(start), 964, 555, 15, muted);
    drawLabel(formatSimulationTime(std::max(120, sim.tick / 30) * 30), 1288, 555, 15, muted, false, 1);
}

void Dashboard::drawInspector() {
    if (selected < 0) {
        drawLabel("Select a person", 964, 170, 23, paper, true);
        drawLabel("Click a dot to see their health,", 964, 213, 18, muted);
        drawLabel("traits and infection history.", 964, 242, 18, muted);
        return;
    }
    auto& agent = sim.agents[selected];
    if (selected != inspectedId || previousHealthyCount != sim.counts[Healthy]) {
        int root = selected;
        while (sim.agents[root].parent >= 0)
            root = sim.agents[root].parent;
        generation = sim.graph.generation(selected, root);
        descendants = sim.graph.countDescendants(selected);
        inspectedId = selected;
        previousHealthyCount = sim.counts[Healthy];
    }
    drawLabel("Person #" + to_string(selected + 1), 964, 157, 26, paper, true);
    drawLabel(names[agent.health], 1288, 163, 19, palette[agent.health], true, 1);
    drawLabel("Traits", 964, 211, 21, paper, true);
    drawLabel("Bits 7 to 0", 1288, 218, 15, muted, false, 1);
    string bits = std::bitset<8>(agent.traits).to_string();
    for (int i = 0; i < 8; ++i) {
        float x = 964 + i * 41.f;
        drawPanel({x, 250, 35, 39}, bits[i] == '1' ? mint : border);
        drawLabel(bits.substr(i, 1), x + 17, 256, 21, bits[i] == '1' ? ink : paper, true, .5f);
    }
    auto row = [&](float y, string label, string value) {
        drawLabel(label, 964, y, 17, muted);
        drawLabel(value, 1288, y, 17, paper, true, 1);
    };
    row(313, "Role", agent.isDoctor() ? "Doctor" : "Resident");
    row(350, "Speed level", to_string(agent.speedLevel() + 1) + " / 4");
    const char* turns[] = {"Straight", "Gentle", "Curved", "Winding"};
    row(387, "Movement",
        string(turns[agent.movementStyle()]) + (agent.hasLimitedSpeed() ? " / slow" : ""));
    row(424, "Treatment priority", agent.hasPriority() ? "On" : "Off");
    drawLine(964, 472, 1288, 472, border);
    drawLabel("Transmission history", 964, 494, 21, paper, true);
    string source = agent.infectedAt < 0 ? "-" : "No parent";
    if (agent.parent >= 0)
        source = "#" + to_string(agent.parent + 1);
    row(543, "Infection source", source);
    row(583, "Generation (BFS)", agent.infectedAt < 0 ? "-" : to_string(generation));
    row(623, "Direct infections", to_string(sim.graph.children[selected].size()));
    row(663, "Direct and indirect (DFS)", to_string(descendants));
    if (agent.health == Dead)
        row(703, "Died at", formatClock(agent.diedAt));
    else if (agent.target >= 0) {
        string action = agent.health == Infected ? "Seeking doctor"
                        : agent.canTreat()       ? "Seeking patient"
                                                 : "Avoiding";
        row(703, action, "#" + to_string(agent.target + 1));
    } else if (agent.treatedBy >= 0)
        row(703, "Treated by", "Doctor #" + to_string(agent.treatedBy + 1));
    if (agent.health == Healthy) {
        if (drawButton({964, 744, 324, 48}, "Infect this person", false, true))
            sim.infect(selected);
    } else if (drawButton({964, 744, 324, 48}, "Clear selection")) {
        selected = -1;
        tab = 0;
    }
}

void Dashboard::drawStructures() {
    auto row = [&](float y, string label, string value) {
        drawLabel(label, 964, y, 17, muted);
        drawLabel(value, 1288, y, 17, paper, true, 1);
    };
    drawLabel("Contact groups", 964, 160, 22, paper, true);
    drawLabel("All contacts since the start", 964, 196, 16, muted);
    row(240, "Separate groups", formatCount(sim.groups.count));
    row(277, "People in largest group", formatCount(sim.groups.largest));
    row(314, "Pairs at last check", formatCount(int(sim.search.pairs.size())));
    drawLine(964, 359, 1288, 359, border);
    drawLabel("Care and outcomes", 964, 378, 22, paper, true);
    row(426, "Awaiting treatment", formatCount(sim.counts[Infected]));
    row(463, "Next risk check", sim.riskChecks.empty() ? "-" : formatClock(sim.riskChecks.top().due));
    row(500, "Last treatment",
        sim.lastPatient < 0
            ? "-"
            : "#" + to_string(sim.lastDoctor + 1) + " helped #" + to_string(sim.lastPatient + 1));
    row(537, "Treated by doctors", formatCount(sim.assisted));
    drawLine(964, 580, 1288, 580, border);
    drawLabel("Contact search", 964, 602, 22, paper, true);
    bool useTree = drawButton({964, 652, 156, 40}, "Quadtree", !sim.bruteForce);
    bool usePairs = drawButton({1130, 652, 158, 40}, "All pairs", sim.bruteForce);
    if (useTree || usePairs) {
        sim.bruteForce = usePairs;
        sim.refreshSearch();
    }
    row(705, "Distance checks", formatCount(sim.search.checks));
    if (drawButton({964, 750, 324, 42}, "Compare searches"))
        compareSearches();
}

void Dashboard::drawSidebar() {
    drawLine(948, 76, 948, 820, border);
    if (drawButton({964, 89, 96, 38}, "Overview", tab == 0))
        tab = 0;
    if (drawButton({1066, 89, 92, 38}, "Contacts", tab == 1))
        tab = 1;
    if (drawButton({1164, 89, 124, 38}, "Person details", tab == 2))
        tab = 2;
    if (tab == 2)
        return drawInspector();
    if (tab == 1)
        return drawStructures();
    drawLabel("Population", 964, 153, 22, paper, true);
    drawLabel(formatCount(sim.settings.population), 1288, 149, 26, paper, true, 1);
    float start = 964;
    for (int i = 0; i <= Dead; ++i) {
        float fraction = float(sim.counts[i]) / sim.settings.population;
        float width = fraction * 324;
        if (width > 0)
            DrawRectangleRec({start, 198, width, 7}, palette[i]);
        start += width;
        float y = 211.f + i * 29;
        drawHealthMarker({973, y + 11}, Health(i), 5);
        drawLabel(names[i], 990, y, 18);
        drawLabel(formatCount(sim.counts[i]), 1196, y, 18, paper, true, 1);
        drawLabel(formatDecimal(100 * fraction) + "%", 1288, y, 16, muted, false, 1);
    }
    drawLabel("Available doctors", 964, 361, 17, violet);
    string doctors = sim.settings.doctors == 0
                         ? "None"
                         : to_string(sim.availableDoctors()) + " / " + to_string(sim.settings.doctors);
    drawLabel(doctors, 1288, 361, 17, violet, true, 1);
    drawLine(964, 393, 1288, 393, border);
    drawTrend();
    drawLine(964, 592, 1288, 592, border);
    drawLabel(sim.bruteForce ? "All pairs" : "Quadtree search", 964, 608, 22, paper, true);
    drawLabel(formatDecimal(sim.search.milliseconds, 2) + " ms", 1288, 611, 17, mint, true, 1);
    drawLabel("Distance checks", 964, 653, 18, muted);
    drawLabel(formatCount(sim.search.checks), 1288, 653, 18, paper, true, 1);
    drawLabel("Contact pairs", 964, 691, 18, muted);
    drawLabel(formatCount(int(sim.search.pairs.size())), 1288, 691, 18, paper, true, 1);
    if (drawButton({964, 750, 324, 42}, "Compare searches"))
        compareSearches();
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
    drawField(camera);
    drawSidebar();
    // Step, restart and manual infections can all change the clock or counts.
    drawStatus();
    if (modal != Modal::None) {
        bool openedThisFrame = canClick;
        canClick = !openedThisFrame;
        drawModal();
    }
    EndMode2D();
    SetMouseCursor(panning   ? MOUSE_CURSOR_RESIZE_ALL
                   : pointer ? MOUSE_CURSOR_POINTING_HAND
                             : MOUSE_CURSOR_DEFAULT);
}
} // namespace epi
