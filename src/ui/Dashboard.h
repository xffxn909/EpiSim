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
constexpr Color palette[] = {
    mint, coral, {105, 176, 255, 255}, {255, 205, 100, 255}, {155, 166, 182, 255}};
constexpr const char* names[] = {"Healthy", "Infected", "Recovered", "Immune", "Dead"};
constexpr float speeds[] = {0.25f, 0.5f, 1, 2, 4};
enum class Modal { None, Setup, Compare };

// The offset is measured in dashboard units, independent of the window size.
struct FieldView {
    float zoom = 1;
    Vector2 offset{};
    Vector2 toField(Vector2 point) const;
    Vector2 toDashboard(Vector2 point) const;
    void zoomAt(Vector2 anchor, float factor);
    void pan(Vector2 delta);
};

void drawPanel(Rectangle rect, Color color, float radius = 7);
void drawLine(float x, float y, float endX, float endY, Color color, float width = 1);
void drawHealthMarker(Vector2 p, Health state, float size);
string formatCount(int value);
string formatDecimal(double value, int digits = 1);
string formatSimulationTime(int ticks);
string formatClock(int ticks);

struct Dashboard {
    Simulation sim;
    Settings draft;
    bool editingThreshold = false;
    string thresholdInput;
    ContactSearch indexed, exhaustive;
    Modal modal = Modal::None;
    Font regular, bold;
    Vector2 mouse{};
    FieldView view;
    bool panning = false;
    int selected = -1, tab = 0, speedIndex = 2;
    // The history graph changes only when another agent becomes a case.
    int inspectedId = -1, previousHealthyCount = -1;
    int generation = 0, descendants = 0;
    bool paused = false, cells = false, links = false, trails = true, reduced = false;
    bool canClick = true, pointer = false, leftPressed = false, rightPressed = false;
    double accumulatedTime = 0;
    float scale = 1;

    void loadFonts();
    void unloadFonts();
    void drawLabel(string label, float x, float y, float size = 17, Color color = paper,
                   bool strong = false, float align = 0);
    bool drawButton(Rectangle rect, string label, bool active = false, bool primary = false);
    void restart(Settings options);
    void compareSearches();
    void update(double seconds);
    void draw(Vector2 cursor, bool leftClick, bool rightClick);
    void drawControls();
    void drawStatus();
    bool drawDiscoveryThreshold();
    void drawModal();
    void drawField(const Camera2D& layout);
    void handleZoomControls();
    int handleFieldInput();
    void drawHistoryLinks();
    void drawParticles();
    void drawSelection(int hovered);
    void drawLegend();
    void toggleTrails();
    void drawSidebar();
    void drawTrend();
    void drawInspector();
    void drawStructures();
};
} // namespace epi
