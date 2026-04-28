#include "game.h"

#define ADD_PLAT(px, py, pw, ph, pt, msx, mex, msy, mey, spd, cr, cg, cb) do { \
    Platform *p = &lv->platforms[lv->n_platforms++]; \
    p->x=px; p->y=py; p->w=pw; p->h=ph; p->type=pt; \
    p->move_sx=msx; p->move_ex=mex; p->move_sy=msy; p->move_ey=mey; \
    p->move_speed=spd; p->move_t=0; p->move_dir=1; \
    p->base_x=px; p->base_y=py; p->vx=0; p->vy=0; \
    p->color=mkcolor(cr,cg,cb,255); \
} while(0)

#define ADD_COIN(cx, cy, cr, cg, cb) do { \
    Collectible *c = &lv->collectibles[lv->n_collectibles++]; \
    c->x=cx; c->y=cy; c->collected=0; c->bob_phase=randf()*6.28f; \
    c->color=mkcolor(cr,cg,cb,255); \
} while(0)

#define ADD_ENEMY(ex, ey, ew, eh, pl, pr, cr, cg, cb) do { \
    Enemy *e = &lv->enemies[lv->n_enemies++]; \
    e->x=ex; e->y=ey; e->w=ew; e->h=eh; e->vx=60; \
    e->patrol_l=pl; e->patrol_r=pr; e->alive=1; \
    e->squish_t=0; e->color=mkcolor(cr,cg,cb,255); \
} while(0)

void level_init(Level *lv) {
    lv->n_platforms = 0;
    lv->n_collectibles = 0;
    lv->n_enemies = 0;

    /* ════════════ SCREEN 1: Tutorial (0-960) ════════════ */

    /* Ground segments */
    ADD_PLAT(0,    480, 400, 60, PLAT_STATIC, 0,0,0,0, 0, 22,101,52);
    ADD_PLAT(500,  480, 460, 60, PLAT_STATIC, 0,0,0,0, 0, 22,101,52);

    /* Stair platforms */
    ADD_PLAT(120,  400, 120, 20, PLAT_STATIC, 0,0,0,0, 0, 233,69,96);
    ADD_PLAT(280,  340, 120, 20, PLAT_STATIC, 0,0,0,0, 0, 83,52,131);
    ADD_PLAT(440,  280, 120, 20, PLAT_STATIC, 0,0,0,0, 0, 22,199,154);

    /* Extra platforms */
    ADD_PLAT(650,  380, 100, 20, PLAT_STATIC, 0,0,0,0, 0, 162,155,254);
    ADD_PLAT(800,  320, 100, 20, PLAT_STATIC, 0,0,0,0, 0, 233,69,96);

    /* Coins */
    ADD_COIN(160, 370, 255,215,0);
    ADD_COIN(320, 310, 255,215,0);
    ADD_COIN(480, 250, 162,155,254);
    ADD_COIN(680, 350, 255,107,107);
    ADD_COIN(830, 290, 255,215,0);

    /* Enemy */
    ADD_ENEMY(150, 456, 24, 24, 10, 370, 233,69,96);

    /* ════════════ SCREEN 2: Challenge (960-1920) ════════════ */

    /* Ground */
    ADD_PLAT(960,  480, 300, 60, PLAT_STATIC, 0,0,0,0, 0, 22,101,52);
    ADD_PLAT(1500, 480, 420, 60, PLAT_STATIC, 0,0,0,0, 0, 22,101,52);

    /* Moving horizontal platforms over gaps */
    ADD_PLAT(1260, 400, 100, 20, PLAT_MOVING_H, 1260,1380,400,400, 0.4f, 233,69,96);
    ADD_PLAT(1400, 350, 100, 20, PLAT_MOVING_H, 1400,1500,350,350, 0.3f, 83,52,131);

    /* Moving vertical platform */
    ADD_PLAT(1700, 300, 100, 20, PLAT_MOVING_V, 1700,1700,250,420, 0.5f, 22,199,154);

    /* Static platforms */
    ADD_PLAT(1000, 360, 100, 20, PLAT_STATIC, 0,0,0,0, 0, 255,215,0);
    ADD_PLAT(1150, 300, 80,  20, PLAT_STATIC, 0,0,0,0, 0, 162,155,254);
    ADD_PLAT(1600, 400, 120, 20, PLAT_STATIC, 0,0,0,0, 0, 233,69,96);
    ADD_PLAT(1800, 340, 100, 20, PLAT_STATIC, 0,0,0,0, 0, 83,52,131);

    /* Coins */
    ADD_COIN(1030, 330, 255,215,0);
    ADD_COIN(1170, 270, 162,155,254);
    ADD_COIN(1310, 370, 255,215,0);
    ADD_COIN(1450, 320, 255,107,107);
    ADD_COIN(1650, 370, 255,215,0);
    ADD_COIN(1720, 220, 22,199,154);
    ADD_COIN(1830, 310, 162,155,254);

    /* Enemies */
    ADD_ENEMY(1000, 336, 24, 24, 970, 1090, 233,69,96);
    ADD_ENEMY(1600, 376, 24, 24, 1510, 1710, 192,57,43);
    ADD_ENEMY(1800, 316, 24, 24, 1710, 1890, 233,69,96);

    /* ════════════ SCREEN 3: Precision (1920-2880) ════════════ */

    /* Small floating platforms */
    ADD_PLAT(1950, 420, 80,  20, PLAT_STATIC, 0,0,0,0, 0, 233,69,96);
    ADD_PLAT(2080, 360, 80,  20, PLAT_STATIC, 0,0,0,0, 0, 83,52,131);
    ADD_PLAT(2200, 300, 80,  20, PLAT_STATIC, 0,0,0,0, 0, 22,199,154);
    ADD_PLAT(2340, 360, 80,  20, PLAT_STATIC, 0,0,0,0, 0, 255,215,0);
    ADD_PLAT(2480, 420, 80,  20, PLAT_STATIC, 0,0,0,0, 0, 162,155,254);

    /* Moving vertical platform */
    ADD_PLAT(2550, 350, 100, 20, PLAT_MOVING_V, 2550,2550,250,440, 0.6f, 233,69,96);

    /* Ground sections */
    ADD_PLAT(2050, 480, 200, 60, PLAT_STATIC, 0,0,0,0, 0, 22,101,52);
    ADD_PLAT(2650, 480, 230, 60, PLAT_STATIC, 0,0,0,0, 0, 22,101,52);

    /* Higher platforms */
    ADD_PLAT(2700, 380, 100, 20, PLAT_STATIC, 0,0,0,0, 0, 83,52,131);
    ADD_PLAT(2820, 320, 80,  20, PLAT_STATIC, 0,0,0,0, 0, 233,69,96);

    /* Coins */
    ADD_COIN(1970, 390, 255,215,0);
    ADD_COIN(2100, 330, 162,155,254);
    ADD_COIN(2220, 270, 255,107,107);
    ADD_COIN(2360, 330, 255,215,0);
    ADD_COIN(2500, 390, 22,199,154);
    ADD_COIN(2570, 220, 255,215,0);
    ADD_COIN(2720, 350, 162,155,254);
    ADD_COIN(2840, 290, 255,215,0);

    /* Enemies */
    ADD_ENEMY(2060, 456, 24, 24, 2060, 2240, 192,57,43);
    ADD_ENEMY(2660, 456, 24, 24, 2660, 2870, 233,69,96);
    ADD_ENEMY(2700, 356, 24, 24, 2660, 2790, 192,57,43);

    /* ════════════ SCREEN 4: Final stretch (2880-3840) ════════════ */

    /* Ground */
    ADD_PLAT(2900, 480, 200, 60, PLAT_STATIC, 0,0,0,0, 0, 22,101,52);
    ADD_PLAT(3400, 480, 440, 60, PLAT_STATIC, 0,0,0,0, 0, 22,101,52);

    /* Ascending platforms */
    ADD_PLAT(3050, 420, 100, 20, PLAT_STATIC, 0,0,0,0, 0, 22,199,154);
    ADD_PLAT(3150, 360, 100, 20, PLAT_STATIC, 0,0,0,0, 0, 233,69,96);
    ADD_PLAT(3280, 300, 100, 20, PLAT_STATIC, 0,0,0,0, 0, 83,52,131);

    /* Moving platform */
    ADD_PLAT(3350, 240, 100, 20, PLAT_MOVING_H, 3350,3500,240,240, 0.5f, 162,155,254);

    /* Final platforms */
    ADD_PLAT(3500, 360, 120, 20, PLAT_STATIC, 0,0,0,0, 0, 255,215,0);
    ADD_PLAT(3650, 300, 100, 20, PLAT_STATIC, 0,0,0,0, 0, 233,69,96);

    /* Coins */
    ADD_COIN(3080, 390, 255,215,0);
    ADD_COIN(3180, 330, 162,155,254);
    ADD_COIN(3310, 270, 255,107,107);
    ADD_COIN(3400, 210, 22,199,154);
    ADD_COIN(3680, 270, 255,215,0);

    /* Goal */
    lv->goal.x = 3750;
    lv->goal.y = 480;
    lv->goal.h = 80;
    lv->goal.reached = 0;
}
