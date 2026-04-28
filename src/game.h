#ifndef GAME_H
#define GAME_H

#include <SDL2/SDL.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* ── Screen & Level ── */
#define SCREEN_W       960
#define SCREEN_H       540
#define LEVEL_W        3840
#define LEVEL_H        540
#define TILE           32
#define FIXED_DT       (1.0f / 60.0f)
#define MAX_PARTICLES  200

/* ── Physics ── */
#define GRAVITY          1200.0f
#define PLAYER_SPEED     280.0f
#define PLAYER_JUMP_VEL  -520.0f
#define MAX_FALL_SPEED   800.0f
#define FRICTION         0.7f

/* ── Game States ── */
typedef enum { STATE_TITLE, STATE_PLAYING, STATE_DEAD, STATE_WIN, STATE_GAME_OVER } GameState;

/* ── Colors ── */
static inline SDL_Color mkcolor(Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
    SDL_Color c = {r, g, b, a}; return c;
}

/* ── Player ── */
typedef struct {
    float x, y, w, h;
    float vx, vy;
    int on_ground;
    int lives;
    int score;
    int facing;
    float anim_timer;
    int dead;
} Player;

/* ── Platform ── */
typedef enum { PLAT_STATIC, PLAT_MOVING_H, PLAT_MOVING_V } PlatformType;

typedef struct {
    float x, y, w, h;
    PlatformType type;
    float move_sx, move_ex, move_sy, move_ey;
    float move_speed, move_t;
    int move_dir;
    SDL_Color color;
    float base_x, base_y;
    float vx, vy;
} Platform;

#define MAX_PLATFORMS 64

/* ── Collectible ── */
typedef struct {
    float x, y;
    int collected;
    float bob_phase;
    SDL_Color color;
} Collectible;

#define MAX_COLLECTIBLES 40

/* ── Enemy ── */
typedef struct {
    float x, y, w, h;
    float vx;
    float patrol_l, patrol_r;
    int alive;
    float squish_t;
    SDL_Color color;
} Enemy;

#define MAX_ENEMIES 12

/* ── Goal ── */
typedef struct {
    float x, y, h;
    int reached;
} Goal;

/* ── Camera ── */
typedef struct {
    float x, y;
} Camera;

/* ── Particle ── */
typedef struct {
    float x, y, vx, vy;
    float life, max_life;
    SDL_Color color;
    float size;
    int active;
} Particle;

/* ── Input ── */
typedef struct {
    int left, right, jump, enter;
    int jump_pressed, enter_pressed;
} Input;

/* ── Level ── */
typedef struct {
    Platform platforms[MAX_PLATFORMS];
    int n_platforms;
    Collectible collectibles[MAX_COLLECTIBLES];
    int n_collectibles;
    Enemy enemies[MAX_ENEMIES];
    int n_enemies;
    Goal goal;
} Level;

/* ── Global game context ── */
typedef struct {
    SDL_Window   *window;
    SDL_Renderer *renderer;
    GameState     state;
    float         state_timer;
    Player        player;
    Camera        camera;
    Level         level;
    Input         input;
    Particle      particles[MAX_PARTICLES];
    float         time;
    int           quit;
} Game;

/* ── Utility ── */
static inline float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static inline float lerpf(float a, float b, float t) {
    return a + (b - a) * t;
}

static inline float randf(void) {
    return (float)rand() / (float)RAND_MAX;
}

static inline int aabb_overlap(float ax, float ay, float aw, float ah,
                                float bx, float by, float bw, float bh) {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

/* ── Function declarations ── */
void game_init(Game *g);
void game_shutdown(Game *g);
void game_update(Game *g, float dt);
void game_render(Game *g);
void game_handle_input(Game *g);

void player_update(Player *p, const Input *in, float dt);
void player_resolve_platforms(Player *p, Level *lv, float dt);
void physics_update_moving_platforms(Platform *plats, int n, float dt);

void level_init(Level *lv);

void audio_init(void);
typedef enum { SND_JUMP, SND_COLLECT, SND_DIE, SND_STOMP, SND_WIN } SoundType;
void audio_play(SoundType t);
void audio_update(void);
void audio_quit(void);

void particles_spawn(Game *g, float x, float y, SDL_Color col, int count);
void particles_update(Game *g, float dt);
void particles_render(Game *g);

void render_bg(Game *g);
void render_platforms(Game *g);
void render_player(Game *g);
void render_collectibles(Game *g);
void render_enemies(Game *g);
void render_goal(Game *g);
void render_hud(Game *g);
void render_title(Game *g);
void render_overlay(Game *g, const char *title, const char *sub);

/* Render helpers exposed for particles */
void set_color(SDL_Renderer *r, SDL_Color c);
void draw_rect(SDL_Renderer *r, float x, float y, float w, float h, SDL_Color c);

#endif /* GAME_H */
