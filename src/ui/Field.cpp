#include "Dashboard.h"
#include <cmath>
#include <algorithm>

namespace epi {
static Vector2 screenPoint(const Agent& agent) {
    return {field.x + agent.position.x, field.y + agent.position.y};
}

void symbol(Vector2 p, Health state, float size) {
    Color color = palette[state];
    switch (state) {
    case Healthy:
        DrawCircleV(p, size, color);
        break;
    case Infected:
        DrawCircleV(p, size * 2.1f, Fade(color, .13f));
        DrawCircleV(p, size * 1.35f, color);
        DrawCircleV(p, size * .47f, ink);
        break;
    case Recovered:
        DrawRectangleV({p.x - size, p.y - size}, {size * 2, size * 2}, color);
        break;
    case Immune:
        DrawPoly(p, 4, size * 1.5f, 0, color);
        break;
    }
}

static void doctorBadge(Vector2 p) {
    DrawCircleV(p, 8.5f, ink);
    DrawCircleV(p, 7.5f, violet);
    line(p.x - 4.5f, p.y, p.x + 4.5f, p.y, ink, 2.5f);
    line(p.x, p.y - 4.5f, p.x, p.y + 4.5f, ink, 2.5f);
}

void Dashboard::drawField() {
    box(field, {18, 28, 39, 255}, 9);
    for (int y = 15; y < fieldHeight; y += 30)
        for (int x = 15; x < fieldWidth; x += 30)
            DrawCircleV({field.x + x, field.y + y}, 1.f, {40, 55, 69, 255});

    if (cells)
        sim.search.tree.forEachLeaf([](Region r) {
            DrawRectangleLinesEx({field.x + r.x, field.y + r.y, r.width, r.height}, .7f,
                                 {57, 83, 99, 255});
        });

    float radius = sim.settings.population >= 1000 ? 2.7f : 4.0f;
    int nearest = -1;
    float best = 14 * 14;
    bool inside = canClick && CheckCollisionPointRec(mouse, field);
    if (inside) {
        for (int i = 0; i < sim.settings.population; ++i) {
            auto p = screenPoint(sim.agents[i]);
            float d = distanceSquared({p.x, p.y}, {mouse.x, mouse.y});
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

    for (int id = 0; id < sim.settings.population; ++id) {
        const Agent& agent = sim.agents[id];
        if (agent.parent < 0)
            continue;
        bool focus = selected >= 0 && (id == selected || agent.parent == selected);
        bool recent = sim.tick - agent.infectedAt < 32 && !reduced;
        if (focus || recent || links) {
            Vector2 a = screenPoint(sim.agents[agent.parent]), b = screenPoint(agent);
            DrawLineEx(a, b, focus ? 2.f : 1.2f,
                       Fade(focus ? paper : coral, focus    ? .9f
                                                   : recent ? .8f
                                                            : .24f));
            if (focus) {
                float angle = std::atan2(b.y - a.y, b.x - a.x);
                Vector2 mid{a.x + (b.x - a.x) * .65f, a.y + (b.y - a.y) * .65f};
                for (float offset : {-.5f, .5f})
                    line(mid.x, mid.y, mid.x - 8 * std::cos(angle + offset),
                         mid.y - 8 * std::sin(angle + offset), paper, 2);
            }
        }
    }
    if (sim.lastPatient >= 0 && !reduced && sim.tick - sim.agents[sim.lastPatient].helpedAt < 24)
        DrawLineEx(screenPoint(sim.agents[sim.lastDoctor]), screenPoint(sim.agents[sim.lastPatient]),
                   1.7f, Fade(violet, .7f));

    for (const auto& agent : sim.agents) {
        Vector2 p = screenPoint(agent);
        if (trails && !reduced) {
            for (int i = 1; i <= 4; ++i) {
                float t = i * .065f;
                Vector2 tail{p.x - agent.velocity.x * t, p.y - agent.velocity.y * t};
                if (CheckCollisionPointRec(tail, field))
                    DrawCircleV(tail, radius * (1 - i * .16f),
                                Fade(palette[agent.health], .42f - i * .08f));
            }
        }
        symbol(p, agent.health, radius);
        if (!reduced && agent.infectedAt >= 0 && sim.tick - agent.infectedAt < 36) {
            float t = (sim.tick - agent.infectedAt) / 36.f;
            DrawRing(p, 6 + t * 12, 7.5f + t * 12, 0, 360, 32, Fade(coral, 1 - t));
        }
    }
    for (int i = 0; i < sim.settings.doctors; ++i) {
        Vector2 p = screenPoint(sim.agents[i]);
        doctorBadge(p);
        symbol({p.x + 6, p.y + 6}, sim.agents[i].health, 2.8f);
    }
    for (int id : {nearest, selected}) {
        if (id < 0)
            continue;
        auto p = screenPoint(sim.agents[id]);
        DrawRing(p, 10, 11.5f, 0, 360, 32, paper);
        if (id == selected) {
            DrawRing(p, 16.5f, 17.5f, 0, 360, 48, Fade(paper, .5f));
            float x = std::clamp(p.x + 12, field.x + 2, field.x + field.width - 68);
            float y = std::max(field.y + 2, p.y - 31);
            box({x, y, 64, 24}, paper, 5);
            text("#" + to_string(id + 1), x + 32, y + 2, 15, ink, true, .5f);
        }
    }

    float x = 44;
    for (int i = 0; i < 4; ++i) {
        symbol({x, 731}, Health(i), 5);
        text(names[i], x + 14, 719, 17, muted);
        x += 128;
    }
    doctorBadge({x, 731});
    text("Doctor", x + 15, 719, 17, muted);
}
} // namespace epi
