#include "game.h"

/* Forward declarations for state transitions */
static void start_playing(Game *g);
static void start_title(Game *g);

void game_init(Game *g) {
    level_init(&g->level);
    memset(g->particles, 0, sizeof(g->particles));
}

void game_shutdown(Game *g) {
    (void)g;
}

static void reset_player(Player *p) {
    p->x = 100; p->y = 300;
    p->w = 24;  p->h = 32;
    p->vx = 0;  p->vy = 0;
    p->on_ground = 0;
    p->lives = 3;
    p->score = 0;
    p->facing = 1;
    p->anim_timer = 0;
    p->dead = 0;
}

static void start_playing(Game *g) {
    level_init(&g->level);
    memset(g->particles, 0, sizeof(g->particles));
    reset_player(&g->player);
    g->camera.x = 0;
    g->camera.y = 0;
    g->state = STATE_PLAYING;
    g->state_timer = 0;
    audio_play(SND_WIN);
}

static void start_title(Game *g) {
    g->state = STATE_TITLE;
    g->state_timer = 0;
    memset(g->particles, 0, sizeof(g->particles));
}

void game_handle_input(Game *g) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) {
            g->quit = 1;
        }
    }

    const Uint8 *keys = SDL_GetKeyboardState(NULL);
    g->input.left  = keys[SDL_SCANCODE_LEFT]  || keys[SDL_SCANCODE_A];
    g->input.right = keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D];

    int prev_jump   = g->input.jump;
    int prev_enter  = g->input.enter;
    g->input.jump  = keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_SPACE];
    g->input.enter = keys[SDL_SCANCODE_RETURN] || keys[SDL_SCANCODE_KP_ENTER];
    g->input.jump_pressed  = g->input.jump  && !prev_jump;
    g->input.enter_pressed = g->input.enter && !prev_enter;
}

void game_update(Game *g, float dt) {
    g->time += dt;
    g->state_timer += dt;

    switch (g->state) {
    case STATE_TITLE:
        particles_update(g, dt);
        if (g->input.enter_pressed) {
            start_playing(g);
        }
        break;

    case STATE_PLAYING:
        physics_update_moving_platforms(g->level.platforms, g->level.n_platforms, dt);
        player_update(&g->player, &g->input, dt);
        player_resolve_platforms(&g->player, &g->level, dt);

        /* Camera follow */
        float cx = g->player.x + g->player.w / 2 - SCREEN_W / 2;
        float cy = g->player.y + g->player.h / 2 - SCREEN_H * 0.6f;
        g->camera.x = lerpf(g->camera.x, cx, 0.08f);
        g->camera.y = lerpf(g->camera.y, cy, 0.08f);
        g->camera.x = clampf(g->camera.x, 0, LEVEL_W - SCREEN_W);
        g->camera.y = clampf(g->camera.y, 0, LEVEL_H - SCREEN_H);

        /* Collectible collision */
        for (int i = 0; i < g->level.n_collectibles; i++) {
            Collectible *c = &g->level.collectibles[i];
            if (c->collected) continue;
            if (aabb_overlap(g->player.x, g->player.y, g->player.w, g->player.h,
                             c->x - 8, c->y - 8, 16, 16)) {
                c->collected = 1;
                g->player.score += 50;
                particles_spawn(g, c->x, c->y, c->color, 12);
                audio_play(SND_COLLECT);
            }
        }

        /* Enemy update & collision */
        for (int i = 0; i < g->level.n_enemies; i++) {
            Enemy *e = &g->level.enemies[i];
            if (!e->alive) {
                if (e->squish_t > 0) e->squish_t -= dt;
                continue;
            }
            e->x += e->vx * dt;
            if (e->x <= e->patrol_l || e->x + e->w >= e->patrol_r) {
                e->vx = -e->vx;
                e->x = clampf(e->x, e->patrol_l, e->patrol_r - e->w);
            }
            if (aabb_overlap(g->player.x, g->player.y, g->player.w, g->player.h,
                             e->x, e->y, e->w, e->h)) {
                if (g->player.vy > 0 && g->player.y + g->player.h < e->y + e->h * 0.6f) {
                    e->alive = 0;
                    e->squish_t = 0.3f;
                    g->player.vy = PLAYER_JUMP_VEL * 0.6f;
                    g->player.score += 100;
                    particles_spawn(g, e->x + e->w / 2, e->y, e->color, 8);
                    audio_play(SND_STOMP);
                } else if (!g->player.dead) {
                    g->player.dead = 1;
                    g->player.lives--;
                    particles_spawn(g, g->player.x + g->player.w/2, g->player.y + g->player.h/2,
                                    mkcolor(233, 69, 96, 255), 20);
                    audio_play(SND_DIE);
                    if (g->player.lives <= 0) {
                        g->state = STATE_GAME_OVER;
                        g->state_timer = 0;
                    } else {
                        g->state = STATE_DEAD;
                        g->state_timer = 0;
                    }
                }
            }
        }

        /* Goal check */
        if (!g->level.goal.reached &&
            aabb_overlap(g->player.x, g->player.y, g->player.w, g->player.h,
                         g->level.goal.x - 8, g->level.goal.y - g->level.goal.h, 24, g->level.goal.h)) {
            g->level.goal.reached = 1;
            g->state = STATE_WIN;
            g->state_timer = 0;
            audio_play(SND_WIN);
            particles_spawn(g, g->level.goal.x, g->level.goal.y - g->level.goal.h,
                            mkcolor(255, 255, 100, 255), 30);
        }

        /* Fall off screen */
        if (g->player.y > LEVEL_H + 100 && !g->player.dead) {
            g->player.dead = 1;
            g->player.lives--;
            audio_play(SND_DIE);
            if (g->player.lives <= 0) {
                g->state = STATE_GAME_OVER;
                g->state_timer = 0;
            } else {
                g->state = STATE_DEAD;
                g->state_timer = 0;
            }
        }

        particles_update(g, dt);
        break;

    case STATE_DEAD:
        particles_update(g, dt);
        if (g->state_timer > 1.0f) {
            reset_player(&g->player);
            g->camera.x = 0;
            g->camera.y = 0;
            g->state = STATE_PLAYING;
            g->state_timer = 0;
        }
        break;

    case STATE_WIN:
        particles_update(g, dt);
        if (g->state_timer > 0.5f) {
            particles_spawn(g,
                g->level.goal.x, g->level.goal.y - g->level.goal.h,
                (SDL_Color){(Uint8)(rand()%200+55), (Uint8)(rand()%200+55), (Uint8)(rand()%200+55), 255}, 3);
        }
        if (g->state_timer > 4.0f && g->input.enter_pressed) {
            start_title(g);
        }
        break;

    case STATE_GAME_OVER:
        particles_update(g, dt);
        if (g->input.enter_pressed && g->state_timer > 1.0f) {
            start_title(g);
        }
        break;
    }
}

void game_render(Game *g) {
    switch (g->state) {
    case STATE_TITLE:
        render_bg(g);
        render_title(g);
        particles_render(g);
        break;
    case STATE_PLAYING:
    case STATE_DEAD:
        render_bg(g);
        render_platforms(g);
        render_collectibles(g);
        render_enemies(g);
        render_goal(g);
        if (!g->player.dead) render_player(g);
        render_hud(g);
        particles_render(g);
        if (g->state == STATE_DEAD) {
            render_overlay(g, "Ouch!", "Press Enter to restart");
        }
        break;
    case STATE_WIN:
        render_bg(g);
        render_platforms(g);
        render_goal(g);
        render_hud(g);
        particles_render(g);
        render_overlay(g, "You Win!", "Press Enter to continue");
        break;
    case STATE_GAME_OVER:
        render_bg(g);
        render_overlay(g, "Game Over", "Press Enter to return to title");
        particles_render(g);
        break;
    }
}
