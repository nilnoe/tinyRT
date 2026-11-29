// main.c -std=c23
#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL_main.h>

#include "core.h"

SDL_AppResult SDL_AppInit
(void **appstate, [[maybe_unused]] int argc, [[maybe_unused]] char *argv[]) {
    Application *app    = calloc(1, sizeof(*app));
    *appstate           = app;
    if (! app)                                              return SDL_APP_FAILURE;
    if (! scc(      SDL_Init(SDL_INIT_VIDEO))) return SDL_APP_FAILURE;
    if (!(app->window   = rt_create_sdl_window()))          return SDL_APP_FAILURE;
    if (!(app->renderer = scp(SDL_CreateRenderer(app->window, nullptr)))) return SDL_APP_FAILURE;
    if (! scc(      SDL_SetRenderVSync(app->renderer, 1))) { printf("vsync is not enabled\n"); }
    if (! rt_allocate_buffer(app))                          return SDL_APP_FAILURE;
    if (! rt_init_scene(app))                               return SDL_APP_FAILURE;
    if (!(app->texture  = scp(SDL_CreateTexture(app->renderer,
                        SDL_PIXELFORMAT_ABGR8888,
                        SDL_TEXTUREACCESS_STREAMING,
                        app->window_width, app->window_height)))) {
          return SDL_APP_FAILURE;
    }
    //remember to turn off below in right time;
    scc(SDL_SetTextureBlendMode(app->texture, SDL_BLENDMODE_NONE));
    scc(SDL_SetRenderDrawColor(app->renderer, 112, 128, 146, 255));
    app->dirty = true;
    printf("Ok\n");
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
    Application *app = appstate;
    if (app->dirty) {
        scc(SDL_RenderClear(app->renderer));
        rt_draw_in_canvas(app);
        scc(SDL_UpdateTexture(app->texture, nullptr,
                app->buffer, app->window_width * sizeof(Uint32)));
        scc(SDL_RenderTexture(app->renderer, app->texture, nullptr, nullptr));
        scc(SDL_RenderPresent(app->renderer));
        app->dirty = false;
    }
    SDL_Delay(16);
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
    (void)appstate;
    if (event->type == SDL_EVENT_QUIT) return SDL_APP_SUCCESS;
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, [[maybe_unused]] SDL_AppResult result) {
    Application *app = appstate;
    if (!app)          return;
    if (app->buffer)   free(app->buffer);
    if (app->texture)  SDL_DestroyTexture(app->texture);
    if (app->renderer) SDL_DestroyRenderer(app->renderer);
    if (app->window)   SDL_DestroyWindow(app->window);
    free(app);
}
