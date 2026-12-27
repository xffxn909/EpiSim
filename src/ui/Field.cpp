#include "Dashboard.h"
#include "rlgl.h"
#include <cmath>
#include <algorithm>

namespace epi {
static Vector2 agentScreenPosition(const Agent& agent) {
    return {field.x + agent.position.x, field.y + agent.position.y};
}

void drawHealthMarker(Vector2 p, Health state, float size) {
    Color color = palette[state];
    switch (state) {
    case Healthy:
        DrawPoly(p, 16, size, 0, color);
        break;
    case Infected:
        DrawCircleV(p, size * 2.1f, Fade(color, .13f));
        DrawCircleV(p, size * 1.35f, color);
        DrawCircleV(p, size * .47f, ink);
        break;
    case Recovered:
        DrawRectangleV({p.x - size, p.y - size}, {size * 2, size * 2}, color);
        break;
    case Dead:
        drawLine(p.x - size, p.y - size, p.x + size, p.y + size, color, 1.8f);
        drawLine(p.x - size, p.y + size, p.x + size, p.y - size, color, 1.8f);
        break;
    case Immune:
        DrawPoly(p, 4, size * 1.5f, 0, color);
        break;
    }
}

static void drawDoctorBadge(Vector2 p) {
    DrawCircleV(p, 8.5f, ink);
    DrawCircleV(p, 7.5f, violet);
    drawLine(p.x - 4.5f, p.y, p.x + 4.5f, p.y, ink, 2.5f);
    drawLine(p.x, p.y - 4.5f, p.x, p.y + 4.5f, ink, 2.5f);
}

void Dashboard::drawField(const Camera2D& layout) {
    drawPanel(field, {18, 28, 39, 255}, 9);
    int hovered = handleFieldInput();
    // Clip the enlarged world before drawing the fixed-size legend and sidebar.
    auto corner = GetWorldToScreen2D({field.x, field.y}, layout);
    BeginScissorMode(int(std::round(corner.x)), int(std::round(corner.y)),
                     int(std::round(field.width * scale)), int(std::round(field.height * scale)));
    rlPushMatrix();
    rlTranslatef(field.x + view.offset.x, field.y + view.offset.y, 0);
    rlScalef(view.zoom, view.zoom, 1);
    rlTranslatef(-field.x, -field.y, 0);
    for (int y = 15; y < fieldHeight; y += 30)
        for (int x = 15; x < fieldWidth; x += 30)
            DrawRectangleV({field.x + x, field.y + y}, {1.5f, 1.5f}, {40, 55, 69, 255});

    if (cells)
        sim.search.tree.forEachLeaf([](Region r) {
            DrawRectangleLinesEx({field.x + r.x, field.y + r.y, r.width, r.height}, .7f,
                                 {57, 83, 99, 255});
        });

    drawHistoryLinks();
    drawParticles();
    rlPopMatrix();
    drawSelection(hovered);
    EndScissorMode();
    drawLegend();
}

int Dashboard::handleFieldInput() {
    int nearest = -1;
    float hitRadius = std::max(9.f, 14.f / view.zoom);
    float best = hitRadius * hitRadius;
    bool inside = canClick && !panning && CheckCollisionPointRec(mouse, field);
    if (inside) {
        Vector2 target = view.toField(mouse);
        for (int i = 0; i < sim.settings.population; ++i) {
            auto p = agentScreenPosition(sim.agents[i]);
            float d = distanceSquared({p.x, p.y}, {target.x, target.y});
            if (d < best) {
                best = d;
                nearest = i;
            }
        }
        pointer |= nearest >= 0;
        if (leftPressed) {
            selected = nearest;
            tab = selected < 0 ? 0 : 2;
        }
        if (nearest >= 0 && rightPressed)
            sim.infect(nearest);
    }

    return nearest;
}

void Dashboard::drawHistoryLinks() {
    for (int id = 0; id < sim.settings.population; ++id) {
        const Agent& agent = sim.agents[id];
        if (agent.parent < 0)
            continue;
        bool focus = selected >= 0 && (id == selected || agent.parent == selected);
        bool recent = sim.tick - agent.infectedAt < 32 && !reduced;
        if (focus || recent || links) {
            Vector2 a = agentScreenPosition(sim.agents[agent.parent]), b = agentScreenPosition(agent);
            DrawLineEx(a, b, focus ? 2.f : 1.2f,
                       Fade(focus ? paper : coral, focus    ? .9f
                                                   : recent ? .8f
                                                            : .24f));
            if (focus) {
                float angle = std::atan2(b.y - a.y, b.x - a.x);
                Vector2 mid{a.x + (b.x - a.x) * .65f, a.y + (b.y - a.y) * .65f};
                for (float offset : {-.5f, .5f})
                    drawLine(mid.x, mid.y, mid.x - 8 * std::cos(angle + offset),
                             mid.y - 8 * std::sin(angle + offset), paper, 2);
            }
        }
    }
    if (sim.lastPatient >= 0 && !reduced && sim.tick - sim.agents[sim.lastPatient].helpedAt < 24)
        DrawLineEx(agentScreenPosition(sim.agents[sim.lastDoctor]),
                   agentScreenPosition(sim.agents[sim.lastPatient]), 1.7f, Fade(violet, .7f));
}

void Dashboard::drawParticles() {
    float radius = sim.settings.population >= 1000 ? 2.7f : 4.0f;
    for (const auto& agent : sim.agents)
        if (agent.health == Dead)
            drawHealthMarker(agentScreenPosition(agent), Dead, radius);
    for (const auto& agent : sim.agents) {
        if (agent.health == Dead)
            continue;
        Vector2 p = agentScreenPosition(agent);
        if (trails && !reduced) {
            for (int i = 0; i < 4; ++i) {
                Point sample = agent.trail[i];
                Vector2 tail{field.x + sample.x, field.y + sample.y};
                // Twelve sides suffice for a dot at most four pixels wide.
                DrawPoly(tail, 12, radius * (.84f - i * .16f), 0,
                         Fade(palette[agent.health], .34f - i * .08f));
            }
        }
        drawHealthMarker(p, agent.health, radius);
        int eventTick = agent.health == Recovered ? agent.helpedAt : agent.infectedAt;
        if (!reduced && eventTick >= 0 && sim.tick - eventTick < 36) {
            float t = (sim.tick - eventTick) / 36.f;
            DrawRing(p, 6 + t * 12, 7.5f + t * 12, 0, 360, 32, Fade(palette[agent.health], 1 - t));
        }
    }
    for (int i = 0; i < sim.settings.doctors; ++i) {
        if (sim.agents[i].health == Dead)
            continue;
        Vector2 p = agentScreenPosition(sim.agents[i]);
        drawDoctorBadge(p);
        drawHealthMarker({p.x + 6, p.y + 6}, sim.agents[i].health, 2.8f);
    }
}

void Dashboard::drawSelection(int hovered) {
    for (int id : {hovered, selected}) {
        if (id < 0)
            continue;
        auto p = view.toDashboard(agentScreenPosition(sim.agents[id]));
        if (!CheckCollisionPointRec(p, field))
            continue;
        float ring = 10 * view.zoom;
        DrawRing(p, ring, ring + 1.5f, 0, 360, 48, paper);
        if (id == selected) {
            const auto& agent = sim.agents[id];
            if (agent.health != Dead) {
                float range = ContactSearch::radius * view.zoom;
                DrawRing(p, range - .5f, range + .5f, 0, 360, 64, Fade(paper, .5f));
            }
            bool avoid = agent.health == Healthy && !agent.isDoctor();
            if (sim.discovered() && (agent.canTreat() || agent.health == Infected || avoid)) {
                float radius =
                    (avoid ? Simulation::avoidanceRadius : Simulation::careRadius) * view.zoom;
                Color color = avoid ? coral : violet;
                DrawRing(p, radius - .8f, radius + .8f, 0, 360, 128, Fade(color, .65f));
                if (agent.target >= 0) {
                    auto target = view.toDashboard(agentScreenPosition(sim.agents[agent.target]));
                    DrawLineEx(p, target, 2, color);
                }
            }
            float x = std::clamp(p.x + ring + 2, field.x + 2, field.x + field.width - 68);
            float y = std::min(field.y + field.height - 26, p.y - ring - 22);
            if (y < field.y + 2)
                y = p.y + ring + 2;
            drawPanel({x, y, 64, 24}, paper, 5);
            drawLabel("#" + to_string(id + 1), x + 32, y + 2, 15, ink, true, .5f);
        }
    }
}

void Dashboard::drawLegend() {
    float x = 44;
    for (int i = 0; i <= Dead; ++i) {
        drawHealthMarker({x, 731}, Health(i), 5);
        drawLabel(names[i], x + 14, 719, 17, muted);
        x += i == Recovered ? 115 : 98;
    }
    drawDoctorBadge({x, 731});
    drawLabel("Doctor", x + 15, 719, 17, muted);
}
} // namespace epi
