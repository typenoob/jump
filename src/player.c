#include "game.h"

void player_update(Player *p, const Input *in, float dt) {
    if (p->dead) return;

    /* Horizontal movement */
    if (in->left)  { p->vx = -PLAYER_SPEED; p->facing = -1; }
    if (in->right) { p->vx =  PLAYER_SPEED; p->facing =  1; }
    if (!in->left && !in->right) p->vx *= FRICTION;
    if (fabsf(p->vx) < 1.0f) p->vx = 0;

    /* Gravity */
    p->vy += GRAVITY * dt;
    if (p->vy > MAX_FALL_SPEED) p->vy = MAX_FALL_SPEED;

    /* Jump */
    if (in->jump_pressed && p->on_ground) {
        p->vy = PLAYER_JUMP_VEL;
        p->on_ground = 0;
        p->anim_timer = 0.2f;
        audio_play(SND_JUMP);
    }

    /* Animation timer */
    if (p->anim_timer > 0) p->anim_timer -= dt;
}

void player_resolve_platforms(Player *p, Level *lv, float dt) {
    if (p->dead) return;

    /* Move X */
    p->x += p->vx * dt;
    for (int i = 0; i < lv->n_platforms; i++) {
        Platform *pl = &lv->platforms[i];
        float px = pl->base_x, py = pl->base_y;
        if (aabb_overlap(p->x, p->y, p->w, p->h, px, py, pl->w, pl->h)) {
            if (p->vx > 0) p->x = px - p->w;
            else if (p->vx < 0) p->x = px + pl->w;
            p->vx = 0;
        }
    }

    /* Move Y */
    p->y += p->vy * dt;
    p->on_ground = 0;
    for (int i = 0; i < lv->n_platforms; i++) {
        Platform *pl = &lv->platforms[i];
        float px = pl->base_x, py = pl->base_y;
        if (aabb_overlap(p->x, p->y, p->w, p->h, px, py, pl->w, pl->h)) {
            if (p->vy > 0) {
                /* Landing on top */
                p->y = py - p->h;
                p->on_ground = 1;
                if (p->anim_timer <= 0) p->anim_timer = 0.12f;
                /* Moving platform carry */
                if (pl->type == PLAT_MOVING_H) {
                    p->x += pl->vx;
                } else if (pl->type == PLAT_MOVING_V) {
                    p->y += pl->vy;
                }
            } else if (p->vy < 0) {
                /* Hit ceiling */
                p->y = py + pl->h;
            }
            p->vy = 0;
        }
    }
}
