#include "Dashboard.h"
#include <algorithm>
#include <cmath>

namespace epi {
Vector2 FieldView::toField(Vector2 point) const {
    return {field.x + (point.x - field.x - offset.x) / zoom,
            field.y + (point.y - field.y - offset.y) / zoom};
}

Vector2 FieldView::toDashboard(Vector2 point) const {
    return {field.x + (point.x - field.x) * zoom + offset.x,
            field.y + (point.y - field.y) * zoom + offset.y};
}

void FieldView::pan(Vector2 delta) {
    offset.x = std::clamp(offset.x + delta.x, field.width * (1 - zoom), 0.f);
    offset.y = std::clamp(offset.y + delta.y, field.height * (1 - zoom), 0.f);
}

void FieldView::zoomAt(Vector2 anchor, float factor) {
    Vector2 fixedPoint = toField(anchor);
    zoom = std::clamp(zoom * factor, 1.f, 4.f);
    Vector2 moved = toDashboard(fixedPoint);
    pan({anchor.x - moved.x, anchor.y - moved.y});
}

void Dashboard::handleZoomControls() {
    bool smaller = drawButton({32, 85, 40, 34}, "-");
    bool larger = drawButton({152, 85, 40, 34}, "+");
    bool reset = drawButton({202, 85, 112, 34}, "Reset view");
    if (canClick) {
        Vector2 center{field.x + field.width / 2, field.y + field.height / 2};
        if (smaller || IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT))
            view.zoomAt(center, 0.8f);
        if (larger || IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD))
            view.zoomAt(center, 1.25f);
        if (reset || IsKeyPressed(KEY_ZERO) || IsKeyPressed(KEY_KP_0))
            view = {};

        if (CheckCollisionPointRec(mouse, field)) {
            float wheel = GetMouseWheelMove();
            if (wheel != 0)
                view.zoomAt(mouse, std::pow(1.25f, wheel));
            bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
            if (IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE) || (shift && leftPressed))
                panning = true;
        }
    }
    if (!canClick || view.zoom == 1 ||
        (!IsMouseButtonDown(MOUSE_BUTTON_MIDDLE) && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)))
        panning = false;
    if (panning && !leftPressed && !IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)) {
        Vector2 delta = GetMouseDelta();
        view.pan({delta.x / scale, delta.y / scale});
    }
    drawLabel(to_string(int(std::round(view.zoom * 100))) + "%", 112, 91, 16, mint, true, .5f);
}
} // namespace epi
