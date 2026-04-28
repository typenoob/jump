#include "game.h"

/* AABB helpers are inline in game.h; this file provides additional utilities */

void physics_update_moving_platforms(Platform *plats, int n, float dt) {
    for (int i = 0; i < n; i++) {
        Platform *p = &plats[i];
        if (p->type == PLAT_STATIC) {
            p->base_x = p->x;
            p->base_y = p->y;
            continue;
        }
        p->move_t += p->move_dir * p->move_speed * dt;
        if (p->move_t >= 1.0f) { p->move_t = 1.0f; p->move_dir = -1; }
        if (p->move_t <= 0.0f) { p->move_t = 0.0f; p->move_dir = 1; }

        float prev_x = p->base_x, prev_y = p->base_y;
        if (p->type == PLAT_MOVING_H) {
            p->base_x = lerpf(p->move_sx, p->move_ex, p->move_t);
            p->base_y = p->move_sy;
        } else {
            p->base_x = p->move_sx;
            p->base_y = lerpf(p->move_sy, p->move_ey, p->move_t);
        }
        p->vx = (p->base_x - prev_x) / dt;
        p->vy = (p->base_y - prev_y) / dt;
    }
}
