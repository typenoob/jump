#include "game.h"

int main(int argc, char *argv[]) {
    (void)argc; (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        SDL_Log("SDL init failed: %s", SDL_GetError());
        return 1;
    }

    SDL_Window *win = SDL_CreateWindow(
        "Jump!", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCREEN_W, SCREEN_H, SDL_WINDOW_SHOWN);
    if (!win) { SDL_Log("Window failed: %s", SDL_GetError()); SDL_Quit(); return 1; }

    SDL_Renderer *ren = SDL_CreateRenderer(win, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) { SDL_Log("Renderer failed: %s", SDL_GetError()); SDL_DestroyWindow(win); SDL_Quit(); return 1; }

    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);

    audio_init();

    Game game = {0};
    game.window   = win;
    game.renderer = ren;
    game.state    = STATE_TITLE;
    game.state_timer = 0;
    game_init(&game);

    Uint32 prev = SDL_GetTicks();
    float accum = 0;
    int running = 1;

    while (running) {
        Uint32 now = SDL_GetTicks();
        float frame = (now - prev) / 1000.0f;
        if (frame > 0.1f) frame = 0.1f;
        prev = now;
        accum += frame;

        game_handle_input(&game);
        if (game.quit) break;

        while (accum >= FIXED_DT) {
            game_update(&game, FIXED_DT);
            audio_update();
            accum -= FIXED_DT;
        }

        SDL_RenderClear(ren);
        game_render(&game);
        SDL_RenderPresent(ren);
    }

    game_shutdown(&game);
    audio_quit();
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
