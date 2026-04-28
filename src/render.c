#include "game.h"

/* ── Forward declarations for bitmap font ── */
static void draw_text(SDL_Renderer *r, int x, int y, const char *str, SDL_Color c, int scale);
static int text_width(const char *str, int scale);

/* ── Helpers ── */
void set_color(SDL_Renderer *r, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
}

void draw_rect(SDL_Renderer *r, float x, float y, float w, float h, SDL_Color c) {
    set_color(r, c);
    SDL_FRect fr = {x, y, w, h};
    SDL_RenderFillRectF(r, &fr);
}

static void draw_filled_circle(SDL_Renderer *r, int cx, int cy, int rad, SDL_Color c) {
    set_color(r, c);
    for (int dy = -rad; dy <= rad; dy++) {
        for (int dx = -rad; dx <= rad; dx++) {
            if (dx*dx + dy*dy <= rad*rad)
                SDL_RenderDrawPoint(r, cx+dx, cy+dy);
        }
    }
}

/* ── Parallax Background ── */
typedef struct { float x, y, w, h; SDL_Color c; } Shape;

static Shape far_shapes[] = {
    {100,  200, 300, 200, {26, 10, 46, 255}},
    {500,  250, 400, 150, {22, 33, 62, 255}},
    {900,  180, 350, 220, {30, 15, 56, 255}},
    {1400, 220, 300, 180, {18, 25, 50, 255}},
    {1800, 190, 400, 210, {26, 10, 46, 255}},
    {2300, 240, 350, 160, {22, 33, 62, 255}},
    {2700, 200, 300, 200, {30, 15, 56, 255}},
    {3100, 230, 350, 170, {18, 25, 50, 255}},
    {3500, 180, 400, 220, {26, 10, 46, 255}},
};
static int n_far = sizeof(far_shapes)/sizeof(far_shapes[0]);

static Shape mid_shapes[] = {
    {200,  300, 150, 100, {83, 52, 131, 180}},
    {700,  280, 200, 120, {15, 52, 96, 180}},
    {1100, 320, 180, 80,  {233,69,96, 140}},
    {1600, 290, 160, 110, {22,199,154, 160}},
    {2000, 310, 200, 90,  {83, 52, 131, 180}},
    {2500, 280, 170, 120, {15, 52, 96, 180}},
    {3000, 300, 190, 100, {233,69,96, 140}},
    {3400, 320, 150, 80,  {22,199,154, 160}},
};
static int n_mid = sizeof(mid_shapes)/sizeof(mid_shapes[0]);

static Shape near_shapes[] = {
    {150,  380, 80, 60,  {162,155,254, 120}},
    {600,  400, 100,50,  {255,215,0, 100}},
    {1050, 370, 90, 70,  {162,155,254, 120}},
    {1500, 390, 110,60,  {255,107,107, 100}},
    {2100, 380, 80, 50,  {162,155,254, 120}},
    {2600, 400, 100,70,  {255,215,0, 100}},
    {3100, 370, 90, 60,  {162,155,254, 120}},
    {3600, 390, 80, 50,  {255,107,107, 100}},
};
static int n_near = sizeof(near_shapes)/sizeof(near_shapes[0]);

void render_bg(Game *g) {
    SDL_Renderer *r = g->renderer;

    /* Sky gradient (top to bottom) */
    for (int y = 0; y < SCREEN_H; y++) {
        float t = (float)y / SCREEN_H;
        SDL_Color top = {26, 10, 46, 255};
        SDL_Color bot = {15, 52, 96, 255};
        SDL_Color c;
        c.r = (Uint8)lerpf(top.r, bot.r, t);
        c.g = (Uint8)lerpf(top.g, bot.g, t);
        c.b = (Uint8)lerpf(top.b, bot.b, t);
        c.a = 255;
        set_color(r, c);
        SDL_RenderDrawLine(r, 0, y, SCREEN_W, y);
    }

    /* Stars */
    set_color(r, mkcolor(255,255,255,180));
    for (int i = 0; i < 40; i++) {
        int sx = (i * 137 + 53) % SCREEN_W;
        int sy = (i * 97 + 31) % (int)(SCREEN_H * 0.6f);
        float twinkle = 0.5f + 0.5f * sinf(g->time * 2.0f + i);
        if (twinkle > 0.3f)
            SDL_RenderDrawPoint(r, sx, sy);
    }

    /* Parallax layers */
    for (int i = 0; i < n_far; i++) {
        Shape *s = &far_shapes[i];
        float sx = s->x - g->camera.x * 0.1f;
        /* wrap */
        while (sx < -s->w) sx += LEVEL_W * 0.1f + SCREEN_W;
        while (sx > SCREEN_W + 100) sx -= LEVEL_W * 0.1f + SCREEN_W;
        draw_rect(r, sx, s->y, s->w, s->h, s->c);
    }
    for (int i = 0; i < n_mid; i++) {
        Shape *s = &mid_shapes[i];
        float sx = s->x - g->camera.x * 0.25f;
        while (sx < -s->w) sx += LEVEL_W * 0.25f + SCREEN_W;
        while (sx > SCREEN_W + 100) sx -= LEVEL_W * 0.25f + SCREEN_W;
        draw_rect(r, sx, s->y, s->w, s->h, s->c);
    }
    for (int i = 0; i < n_near; i++) {
        Shape *s = &near_shapes[i];
        float sx = s->x - g->camera.x * 0.5f;
        while (sx < -s->w) sx += LEVEL_W * 0.5f + SCREEN_W;
        while (sx > SCREEN_W + 100) sx -= LEVEL_W * 0.5f + SCREEN_W;
        draw_rect(r, sx, s->y, s->w, s->h, s->c);
    }
}

/* ── Platforms ── */
void render_platforms(Game *g) {
    SDL_Renderer *r = g->renderer;
    for (int i = 0; i < g->level.n_platforms; i++) {
        Platform *p = &g->level.platforms[i];
        float sx = p->base_x - g->camera.x;
        float sy = p->base_y - g->camera.y;
        if (sx + p->w < 0 || sx > SCREEN_W) continue;

        /* Depth effect: darker top, lighter middle, dark bottom */
        SDL_Color top_c = { (Uint8)(p->color.r * 0.6f), (Uint8)(p->color.g * 0.6f),
                            (Uint8)(p->color.b * 0.6f), 255 };
        SDL_Color bot_c = { (Uint8)(p->color.r * 0.8f), (Uint8)(p->color.g * 0.8f),
                            (Uint8)(p->color.b * 0.8f), 255 };
        float third = p->h / 3.0f;
        draw_rect(r, sx, sy, p->w, third, top_c);
        draw_rect(r, sx, sy + third, p->w, third, p->color);
        draw_rect(r, sx, sy + third * 2, p->w, third, bot_c);

        /* Moving platform pulse */
        if (p->type != PLAT_STATIC) {
            float pulse = 0.5f + 0.5f * sinf(g->time * 4.0f);
            SDL_Color glow = { (Uint8)(p->color.r * pulse * 0.3f),
                               (Uint8)(p->color.g * pulse * 0.3f),
                               (Uint8)(p->color.b * pulse * 0.3f), 100 };
            draw_rect(r, sx - 2, sy - 2, p->w + 4, p->h + 4, glow);
        }
    }
}

/* ── Player ── */
void render_player(Game *g) {
    SDL_Renderer *r = g->renderer;
    Player *p = &g->player;
    float sx = p->x - g->camera.x;
    float sy = p->y - g->camera.y;

    /* Squash/stretch */
    float scale_x = 1.0f, scale_y = 1.0f;
    if (p->anim_timer > 0) {
        float t = p->anim_timer / 0.2f;
        float pulse = sinf(t * 3.14159f);
        if (!p->on_ground) {
            scale_x = 1.0f - pulse * 0.12f;
            scale_y = 1.0f + pulse * 0.18f;
        } else {
            scale_x = 1.0f + pulse * 0.15f;
            scale_y = 1.0f - pulse * 0.12f;
        }
    }
    if (!p->on_ground && p->anim_timer <= 0) {
        scale_x = 0.92f; scale_y = 1.1f;
    }

    float cx = sx + p->w / 2;
    float cy = sy + p->h / 2;
    float dw = p->w * scale_x;
    float dh = p->h * scale_y;
    float dx = cx - dw / 2;
    float dy = cy - dh / 2;

    /* Body glow */
    SDL_Color glow = {0, 212, 255, 40};
    draw_rect(r, dx - 4, dy - 4, dw + 8, dh + 8, glow);

    /* Body */
    SDL_Color body = {0, 212, 255, 255};
    draw_rect(r, dx + 2, dy + 4, dw - 4, dh - 4, body);

    /* Head */
    SDL_Color head = {80, 230, 255, 255};
    draw_rect(r, dx + 3, dy, dw - 6, 12, head);

    /* Eyes */
    SDL_Color eye_white = {255, 255, 255, 255};
    SDL_Color pupil = {20, 20, 40, 255};
    int ex = p->facing > 0 ? 4 : -4;
    int ey = 5;
    draw_rect(r, dx + dw/2 - 6 + ex, dy + ey, 4, 5, eye_white);
    draw_rect(r, dx + dw/2 + 2 + ex, dy + ey, 4, 5, eye_white);
    draw_rect(r, dx + dw/2 - 5 + ex + p->facing, dy + ey + 1, 2, 3, pupil);
    draw_rect(r, dx + dw/2 + 3 + ex + p->facing, dy + ey + 1, 2, 3, pupil);

    /* Legs */
    SDL_Color legs = {0, 180, 220, 255};
    float leg_anim = sinf(g->time * 12.0f) * (fabsf(p->vx) > 5 ? 3 : 0);
    draw_rect(r, dx + 3, dy + dh - 4, 6, 6 + leg_anim, legs);
    draw_rect(r, dx + dw - 9, dy + dh - 4, 6, 6 - leg_anim, legs);
}

/* ── Collectibles ── */
void render_collectibles(Game *g) {
    SDL_Renderer *r = g->renderer;
    for (int i = 0; i < g->level.n_collectibles; i++) {
        Collectible *c = &g->level.collectibles[i];
        if (c->collected) continue;
        float bob = sinf(g->time * 3.0f + c->bob_phase) * 5;
        float sx = c->x - g->camera.x;
        float sy = c->y - g->camera.y + bob;
        if (sx < -20 || sx > SCREEN_W + 20) continue;

        /* Glow */
        SDL_Color glow = { (Uint8)(c->color.r * 0.3f), (Uint8)(c->color.g * 0.3f),
                           (Uint8)(c->color.b * 0.3f), 80 };
        draw_rect(r, sx - 10, sy - 10, 20, 20, glow);

        /* Diamond shape */
        set_color(r, c->color);
        for (int row = -6; row <= 6; row++) {
            int hw = 6 - abs(row);
            SDL_FRect fr = {sx - hw, sy + row, hw * 2, 1};
            SDL_RenderFillRectF(r, &fr);
        }

        /* Shine */
        set_color(r, mkcolor(255,255,255,150));
        SDL_RenderDrawPoint(r, (int)sx - 1, (int)sy - 2);
    }
}

/* ── Enemies ── */
void render_enemies(Game *g) {
    SDL_Renderer *r = g->renderer;
    for (int i = 0; i < g->level.n_enemies; i++) {
        Enemy *e = &g->level.enemies[i];
        if (!e->alive && e->squish_t <= 0) continue;
        float sx = e->x - g->camera.x;
        float sy = e->y - g->camera.y;
        if (sx + e->w < 0 || sx > SCREEN_W) continue;

        float scale_y = e->alive ? 1.0f : (e->squish_t / 0.3f);
        float dh = e->h * scale_y;

        /* Wobble when alive */
        if (e->alive) {
            sy += sinf(g->time * 5.0f + i) * 2;
        }

        /* Body */
        draw_rect(r, sx, sy + (e->h - dh) * 0.5f, e->w, dh, e->color);

        if (e->alive) {
            /* Spikes on top */
            set_color(r, e->color);
            for (int j = 0; j < 3; j++) {
                float bx = sx + 3 + j * 8;
                SDL_RenderFillRectF(r, &(SDL_FRect){bx, sy + (e->h-dh)*0.5f - 5, 8, 5});
            }
            /* Eyes */
            SDL_Color eye = {255, 255, 255, 255};
            draw_rect(r, sx + 4, sy + 6 + (e->h-dh)*0.5f, 5, 5, eye);
            draw_rect(r, sx + 15, sy + 6 + (e->h-dh)*0.5f, 5, 5, eye);
            SDL_Color pup = {20, 20, 40, 255};
            draw_rect(r, sx + 5, sy + 7 + (e->h-dh)*0.5f, 3, 3, pup);
            draw_rect(r, sx + 16, sy + 7 + (e->h-dh)*0.5f, 3, 3, pup);
        }
    }
}

/* ── Goal ── */
void render_goal(Game *g) {
    SDL_Renderer *r = g->renderer;
    Goal *gl = &g->level.goal;
    float sx = gl->x - g->camera.x;
    float sy = gl->y - g->camera.y;
    if (sx < -30 || sx > SCREEN_W + 30) return;

    /* Pole */
    SDL_Color pole = {180, 180, 180, 255};
    draw_rect(r, sx, sy - gl->h, 4, gl->h, pole);

    /* Flag (waving) */
    SDL_Color flag = {255, 255, 100, 255};
    float wave = sinf(g->time * 3.0f) * 4;
    set_color(r, flag);
    /* Fill triangle with horizontal lines */
    for (int row = 0; row < 30; row++) {
        float t = row / 30.0f;
        float left_x = sx + 4;
        float right_x = lerpf(sx + 4, sx + 30 + wave, t);
        SDL_RenderDrawLine(r, (int)left_x, (int)(sy - gl->h + row),
                               (int)right_x, (int)(sy - gl->h + row));
    }

    /* Star on top */
    SDL_Color star = {255, 215, 0, 255};
    draw_filled_circle(r, (int)(sx + 2), (int)(sy - gl->h - 2), 4, star);

    /* Glow */
    SDL_Color glow = {255, 255, 100, (Uint8)(30 + 20 * sinf(g->time * 2))};
    draw_rect(r, sx - 10, sy - gl->h - 10, 50, gl->h + 20, glow);
}

/* ── HUD ── */
void render_hud(Game *g) {
    SDL_Renderer *r = g->renderer;
    Player *p = &g->player;

    /* Bar */
    SDL_Color bar = {0, 0, 0, 128};
    draw_rect(r, 0, 0, SCREEN_W, 36, bar);

    /* Score text */
    char buf[32];
    SDL_snprintf(buf, sizeof(buf), "Score: %d", p->score);
    SDL_Color text = {255, 255, 255, 255};
    draw_text(r, 10, 8, buf, text, 2);

    /* Lives */
    SDL_Color heart = {233, 69, 96, 255};
    for (int i = 0; i < p->lives; i++) {
        int hx = SCREEN_W - 40 - i * 30;
        int hy = 10;
        draw_rect(r, hx, hy, 8, 8, heart);
        draw_rect(r, hx + 10, hy, 8, 8, heart);
        draw_rect(r, hx + 2, hy + 6, 14, 8, heart);
    }
}

/* ── Title Screen ── */
void render_title(Game *g) {
    SDL_Renderer *r = g->renderer;

    float bounce = sinf(g->time * 2.0f) * 8;

    /* Draw "JUMP!" as big colored blocks */
    int tw = 200, th = 60;
    int tx = SCREEN_W / 2 - tw / 2;
    int ty = SCREEN_H / 3 - th / 2 + (int)bounce;

    /* Title background glow */
    SDL_Color glow = {0, 212, 255, 30};
    draw_rect(r, tx - 20, ty - 20, tw + 40, th + 40, glow);

    /* Title block */
    SDL_Color bg = {0, 212, 255, 200};
    draw_rect(r, tx, ty, tw, th, bg);
    SDL_Color inner = {0, 180, 220, 255};
    draw_rect(r, tx + 3, ty + 3, tw - 6, th - 6, inner);

    /* J letters as simple pattern */
    set_color(r, mkcolor(255,255,255,255));
    /* J */
    SDL_FRect jr = {tx + 20, ty + 10, 12, 40};
    SDL_RenderFillRectF(r, &jr);
    jr = (SDL_FRect){tx + 12, ty + 40, 20, 10};
    SDL_RenderFillRectF(r, &jr);
    jr = (SDL_FRect){tx + 12, ty + 40, 8, 10};
    SDL_RenderFillRectF(r, &jr);
    /* U */
    jr = (SDL_FRect){tx + 48, ty + 10, 12, 40};
    SDL_RenderFillRectF(r, &jr);
    jr = (SDL_FRect){tx + 70, ty + 10, 12, 40};
    SDL_RenderFillRectF(r, &jr);
    jr = (SDL_FRect){tx + 48, ty + 40, 34, 10};
    SDL_RenderFillRectF(r, &jr);
    /* M */
    jr = (SDL_FRect){tx + 96, ty + 10, 12, 40};
    SDL_RenderFillRectF(r, &jr);
    jr = (SDL_FRect){tx + 124, ty + 10, 12, 40};
    SDL_RenderFillRectF(r, &jr);
    jr = (SDL_FRect){tx + 108, ty + 10, 8, 16};
    SDL_RenderFillRectF(r, &jr);
    jr = (SDL_FRect){tx + 120, ty + 10, 8, 16};
    SDL_RenderFillRectF(r, &jr);
    /* P */
    jr = (SDL_FRect){tx + 150, ty + 10, 12, 50};
    SDL_RenderFillRectF(r, &jr);
    jr = (SDL_FRect){tx + 150, ty + 10, 30, 12};
    SDL_RenderFillRectF(r, &jr);
    jr = (SDL_FRect){tx + 168, ty + 10, 12, 22};
    SDL_RenderFillRectF(r, &jr);
    jr = (SDL_FRect){tx + 150, ty + 22, 30, 12};
    SDL_RenderFillRectF(r, &jr);
    /* ! */
    jr = (SDL_FRect){tx + 188, ty + 10, 8, 30};
    SDL_RenderFillRectF(r, &jr);
    jr = (SDL_FRect){tx + 188, ty + 44, 8, 6};
    SDL_RenderFillRectF(r, &jr);

    /* Subtitle */
    int suby = ty + th + 40;
    SDL_Color sub = {255, 255, 255, 255};
    float sub_alpha = 0.5f + 0.5f * sinf(g->time * 2.5f);
    sub.a = (Uint8)(255 * sub_alpha);
    const char *press = "Press Enter to Start";
    int pw = text_width(press, 2);
    draw_text(r, SCREEN_W / 2 - pw / 2, suby, press, sub, 2);

    /* Controls info */
    SDL_Color ctrl = {200, 200, 200, 180};
    int cy = suby + 24;
    const char *keys = "Arrow Keys / WASD to Move - Space to Jump";
    int kw = text_width(keys, 1);
    draw_text(r, SCREEN_W / 2 - kw / 2, cy, keys, ctrl, 1);
}

/* ── Simple 5x7 bitmap font ── */
static const unsigned char font_data[96][5] = {
    {0x00,0x00,0x00,0x00,0x00}, /* ' ' 0 */
    {0x00,0x5F,0x00,0x00,0x00}, /* '!' 1 */
    {0x00,0x03,0x00,0x03,0x00}, /* '"' 2 */
    {0x14,0x3E,0x14,0x3E,0x14}, /* '#' 3 */
    {0x24,0x2A,0x7F,0x2A,0x12}, /* '$' 4 */
    {0x63,0x13,0x08,0x64,0x63}, /* '%' 5 */
    {0x36,0x49,0x56,0x20,0x50}, /* '&' 6 */
    {0x00,0x07,0x00,0x00,0x00}, /* ''' 7 */
    {0x00,0x3E,0x41,0x00,0x00}, /* '(' 8 */
    {0x00,0x41,0x3E,0x00,0x00}, /* ')' 9 */
    {0x08,0x3E,0x1C,0x3E,0x08}, /* '*' 10 */
    {0x08,0x08,0x3E,0x08,0x08}, /* '+' 11 */
    {0x00,0xA0,0x60,0x00,0x00}, /* ',' 12 */
    {0x08,0x08,0x08,0x08,0x08}, /* '-' 13 */
    {0x00,0x60,0x60,0x00,0x00}, /* '.' 14 */
    {0x60,0x18,0x06,0x01,0x00}, /* '/' 15 */
    {0x3E,0x51,0x49,0x45,0x3E}, /* '0' 16 */
    {0x00,0x42,0x7F,0x40,0x00}, /* '1' 17 */
    {0x72,0x49,0x49,0x49,0x46}, /* '2' 18 */
    {0x21,0x41,0x49,0x4D,0x33}, /* '3' 19 */
    {0x18,0x14,0x12,0x7F,0x10}, /* '4' 20 */
    {0x27,0x45,0x45,0x45,0x39}, /* '5' 21 */
    {0x3C,0x4A,0x49,0x49,0x30}, /* '6' 22 */
    {0x01,0x71,0x09,0x05,0x03}, /* '7' 23 */
    {0x36,0x49,0x49,0x49,0x36}, /* '8' 24 */
    {0x06,0x49,0x49,0x29,0x1E}, /* '9' 25 */
    {0x00,0x6C,0x6C,0x00,0x00}, /* ':' 26 */
    {0x00,0xEC,0x6C,0x00,0x00}, /* ';' 27 */
    {0x08,0x14,0x22,0x41,0x00}, /* '<' 28 */
    {0x14,0x14,0x14,0x14,0x14}, /* '=' 29 */
    {0x00,0x41,0x22,0x14,0x08}, /* '>' 30 */
    {0x02,0x01,0x59,0x09,0x06}, /* '?' 31 */
    {0x3E,0x41,0x5D,0x55,0x1E}, /* '@' 32 */
    {0x7E,0x11,0x11,0x11,0x7E}, /* 'A' 33 */
    {0x7F,0x49,0x49,0x49,0x36}, /* 'B' 34 */
    {0x3E,0x41,0x41,0x41,0x22}, /* 'C' 35 */
    {0x7F,0x41,0x41,0x41,0x3E}, /* 'D' 36 */
    {0x7F,0x49,0x49,0x49,0x41}, /* 'E' 37 */
    {0x7F,0x09,0x09,0x09,0x01}, /* 'F' 38 */
    {0x3E,0x41,0x49,0x49,0x7A}, /* 'G' 39 */
    {0x7F,0x08,0x08,0x08,0x7F}, /* 'H' 40 */
    {0x00,0x41,0x7F,0x41,0x00}, /* 'I' 41 */
    {0x20,0x40,0x41,0x3F,0x01}, /* 'J' 42 */
    {0x7F,0x08,0x14,0x22,0x41}, /* 'K' 43 */
    {0x7F,0x40,0x40,0x40,0x40}, /* 'L' 44 */
    {0x7F,0x02,0x0C,0x02,0x7F}, /* 'M' 45 */
    {0x7F,0x04,0x08,0x10,0x7F}, /* 'N' 46 */
    {0x3E,0x41,0x41,0x41,0x3E}, /* 'O' 47 */
    {0x7F,0x09,0x09,0x09,0x06}, /* 'P' 48 */
    {0x3E,0x41,0x51,0x21,0x5E}, /* 'Q' 49 */
    {0x7F,0x09,0x19,0x29,0x46}, /* 'R' 50 */
    {0x26,0x49,0x49,0x49,0x32}, /* 'S' 51 */
    {0x01,0x01,0x7F,0x01,0x01}, /* 'T' 52 */
    {0x3F,0x40,0x40,0x40,0x3F}, /* 'U' 53 */
    {0x0F,0x30,0x40,0x30,0x0F}, /* 'V' 54 */
    {0x3F,0x40,0x3C,0x40,0x3F}, /* 'W' 55 */
    {0x63,0x14,0x08,0x14,0x63}, /* 'X' 56 */
    {0x07,0x08,0x70,0x08,0x07}, /* 'Y' 57 */
    {0x71,0x49,0x45,0x43,0x00}, /* 'Z' 58 */
    {0x00,0x7F,0x41,0x41,0x00}, /* '[' 59 */
    {0x01,0x06,0x18,0x60,0x00}, /* '\' 60 */
    {0x00,0x41,0x41,0x7F,0x00}, /* ']' 61 */
    {0x04,0x02,0x01,0x02,0x04}, /* '^' 62 */
    {0x40,0x40,0x40,0x40,0x40}, /* '_' 63 */
    {0x00,0x01,0x02,0x04,0x00}, /* '`' 64 */
    {0x20,0x54,0x54,0x54,0x78}, /* 'a' 65 */
    {0x7F,0x44,0x44,0x44,0x38}, /* 'b' 66 */
    {0x38,0x44,0x44,0x44,0x44}, /* 'c' 67 */
    {0x38,0x44,0x44,0x44,0x7F}, /* 'd' 68 */
    {0x38,0x54,0x54,0x54,0x18}, /* 'e' 69 */
    {0x04,0x04,0x7E,0x05,0x05}, /* 'f' 70 */
    {0x0C,0x52,0x52,0x52,0x3E}, /* 'g' 71 */
    {0x7F,0x04,0x04,0x78,0x00}, /* 'h' 72 */
    {0x00,0x00,0x7D,0x40,0x00}, /* 'i' 73 */
    {0x40,0x80,0x88,0x7A,0x00}, /* 'j' 74 */
    {0x7F,0x10,0x28,0x44,0x00}, /* 'k' 75 */
    {0x00,0x00,0x7F,0x40,0x00}, /* 'l' 76 */
    {0x7C,0x04,0x18,0x04,0x7C}, /* 'm' 77 */
    {0x7C,0x04,0x04,0x78,0x00}, /* 'n' 78 */
    {0x38,0x44,0x44,0x44,0x38}, /* 'o' 79 */
    {0xFC,0x14,0x14,0x14,0x08}, /* 'p' 80 */
    {0x08,0x14,0x14,0x14,0xFC}, /* 'q' 81 */
    {0x7C,0x04,0x04,0x04,0x00}, /* 'r' 82 */
    {0x48,0x54,0x54,0x54,0x24}, /* 's' 83 */
    {0x04,0x3F,0x44,0x40,0x20}, /* 't' 84 */
    {0x3C,0x40,0x40,0x20,0x7C}, /* 'u' 85 */
    {0x0C,0x30,0x40,0x30,0x0C}, /* 'v' 86 */
    {0x1C,0x60,0x1C,0x60,0x1C}, /* 'w' 87 */
    {0x44,0x28,0x10,0x28,0x44}, /* 'x' 88 */
    {0x0C,0x50,0x50,0x50,0x3C}, /* 'y' 89 */
    {0x64,0x4C,0x54,0x64,0x00}, /* 'z' 90 */
    {0x00,0x08,0x36,0x41,0x00}, /* '{' 91 */
    {0x00,0x00,0x7F,0x00,0x00}, /* '|' 92 */
    {0x00,0x41,0x36,0x08,0x00}, /* '}' 93 */
    {0x08,0x04,0x08,0x10,0x08}, /* '~' 94 */
};

static void draw_char(SDL_Renderer *r, int x, int y, char ch, SDL_Color c, int scale) {
    int idx = ch - 32;
    if (idx < 0 || idx > 95) return;
    set_color(r, c);
    const unsigned char *bits = font_data[idx];
    for (int col = 0; col < 5; col++) {
        unsigned char b = bits[col];
        for (int row = 0; row < 7; row++) {
            if (b & (1 << row)) {
                SDL_FRect rect = {
                    (float)(x + col * scale),
                    (float)(y + row * scale),
                    (float)scale,
                    (float)scale
                };
                SDL_RenderFillRectF(r, &rect);
            }
        }
    }
}

static void draw_text(SDL_Renderer *r, int x, int y, const char *str, SDL_Color c, int scale) {
    int cx = x;
    while (*str) {
        draw_char(r, cx, y, *str, c, scale);
        cx += 6 * scale;
        str++;
    }
}

static int text_width(const char *str, int scale) {
    return (int)strlen(str) * 6 * scale;
}

/* ── Overlay (win/death/game over) ── */
void render_overlay(Game *g, const char *title, const char *sub) {
    SDL_Renderer *r = g->renderer;

    /* Dim background */
    SDL_Color dim = {0, 0, 0, 150};
    draw_rect(r, 0, 0, SCREEN_W, SCREEN_H, dim);

    /* Center box */
    int bw = 400, bh = 140;
    int bx = SCREEN_W / 2 - bw / 2;
    int by = SCREEN_H / 2 - bh / 2;

    SDL_Color box = {20, 20, 40, 220};
    draw_rect(r, bx, by, bw, bh, box);

    SDL_Color border = {0, 212, 255, 255};
    draw_rect(r, bx, by, bw, 3, border);
    draw_rect(r, bx, by + bh - 3, bw, 3, border);

    /* Title text */
    SDL_Color title_c = {255, 255, 255, 255};
    int tw = text_width(title, 3);
    draw_text(r, SCREEN_W / 2 - tw / 2, by + 20, title, title_c, 3);

    /* Sub text */
    SDL_Color sub_c = {200, 200, 200, 200};
    int sw = text_width(sub, 2);
    draw_text(r, SCREEN_W / 2 - sw / 2, by + 65, sub, sub_c, 2);

    /* Score */
    if (g->state == STATE_DEAD || g->state == STATE_WIN || g->state == STATE_GAME_OVER) {
        char buf[32];
        SDL_snprintf(buf, sizeof(buf), "Score: %d", g->player.score);
        SDL_Color sc = {255, 215, 0, 255};
        int scorew = text_width(buf, 2);
        draw_text(r, SCREEN_W / 2 - scorew / 2, by + 95, buf, sc, 2);
    }
}
