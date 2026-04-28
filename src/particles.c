#include "game.h"

static Particle *find_free(Game *g) {
    for (int i = 0; i < MAX_PARTICLES; i++)
        if (!g->particles[i].active) return &g->particles[i];
    return NULL;
}

void particles_spawn(Game *g, float x, float y, SDL_Color col, int count) {
    for (int i = 0; i < count; i++) {
        Particle *p = find_free(g);
        if (!p) return;
        p->x = x;
        p->y = y;
        float angle = randf() * 6.2832f;
        float speed = 80 + randf() * 200;
        p->vx = cosf(angle) * speed;
        p->vy = sinf(angle) * speed - 100;
        p->life = 0.4f + randf() * 0.6f;
        p->max_life = p->life;
        p->color = col;
        p->size = 2 + randf() * 4;
        p->active = 1;
    }
}

void particles_update(Game *g, float dt) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &g->particles[i];
        if (!p->active) continue;
        p->x += p->vx * dt;
        p->y += p->vy * dt;
        p->vy += 400 * dt;
        p->life -= dt;
        if (p->life <= 0) p->active = 0;
    }
}

void particles_render(Game *g) {
    SDL_Renderer *r = g->renderer;
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &g->particles[i];
        if (!p->active) continue;
        float alpha = p->life / p->max_life;
        SDL_Color c = p->color;
        c.a = (Uint8)(alpha * 255);
        float sx = p->x - g->camera.x;
        float sy = p->y - g->camera.y;
        float sz = p->size * (0.5f + 0.5f * alpha);
        draw_rect(r, sx - sz/2, sy - sz/2, sz, sz, c);
    }
}
