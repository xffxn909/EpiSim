#pragma once
#include "simulation/Simulation.h"
#include "raylib.h"
#include <string>

namespace epi {
using std::string;
using std::to_string;
constexpr float layoutWidth = 1320, layoutHeight = 820;
constexpr Rectangle field{32, 128, fieldWidth, fieldHeight};
constexpr Color ink{13, 19, 27, 255}, panel{20, 29, 40, 255}, border{48, 63, 78, 255};
constexpr Color paper{233, 241, 247, 255}, muted{157, 178, 196, 255}, mint{111, 231, 197, 255};
constexpr Color coral{255, 109, 100, 255}, violet{190, 156, 255, 255};
constexpr Color palette[] = {mint, coral, {105, 176, 255, 255}, {255, 205, 100, 255}};
constexpr const char* names[] = {"Healthy", "Infected", "Recovered", "Immune"};
constexpr float speeds[] = {0.25f, 0.5f, 1, 2, 4};
enum class Modal { None, Setup, Compare };

void box(Rectangle rect, Color color, float radius = 7);
void line(float x, float y, float endX, float endY, Color color, float width = 1);
void symbol(Vector2 p, Health state, float size);
string number(int value);
string decimal(double value, int digits = 1);
string clockLabel(int ticks);

struct Dashboard {
    Simulation sim;
    Settings draft;
    ContactSearch indexed, exhaustive;
    Modal modal = Modal::None;
    Font regular, bold;
    Vector2 mouse{};
    int selected = -1, tab = 0, speedIndex = 2;
    bool paused = false, cells = false, links = false, trails = true, reduced = false;
    bool canClick = true, pointer = false, leftPressed = false, rightPressed = false;
    double accumulatedTime = 0;
    float scale = 1;

    void loadFonts();
    void unloadFonts();
    void text(string label, float x, float y, float size = 17, Color color = paper, bool strong = false,
              float align = 0);
    bool button(Rectangle rect, string label, bool active = false, bool primary = false);
    void restart(Settings options);
    void compare();
    void update(double seconds);
    void draw(Vector2 cursor, bool leftClick, bool rightClick);
    void drawControls();
    void drawModal();
    void drawField();
    void drawSidebar();
    void drawTrend();
    void drawInspector();
    void drawStructures();
};
} // namespace epi
