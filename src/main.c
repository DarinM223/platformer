#include <GL/glew.h>

#include "bitset.h"
#include "cglm/cglm.h"
#include "engine.h"
#include <stdio.h>
#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

static SDL_Window *g_window = NULL;
static SDL_Renderer *g_renderer = NULL;
static SDL_GLContext g_context = NULL;

SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    bitset_t *b = bitset_create();
    if (!b) {
        return SDL_APP_FAILURE;
    }
    bitset_set(b, 100);
    bitset_print(b);
    bitset_free(b);

    vec2 v;
    glm_vec2_zero(v);

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        return SDL_APP_FAILURE;
    }
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE;
    if (!SDL_CreateWindowAndRenderer("Hello", 640, 480, flags, &g_window,
                                     &g_renderer)) {
        return SDL_APP_FAILURE;
    }
    if (!(g_context = SDL_GL_CreateContext(g_window))) {
        return SDL_APP_FAILURE;
    }
    if (!SDL_GL_MakeCurrent(g_window, g_context)) {
        return SDL_APP_FAILURE;
    }

    glewExperimental = true;
    GLenum glew_error = glewInit();
    if (glew_error != GLEW_OK) {
        printf("Error initializing GLEW: %s\n", glewGetErrorString(glew_error));
        return SDL_APP_FAILURE;
    }

    static engine engine = {0};
    engine_init(&engine);
    *appstate = &engine;
    return SDL_APP_CONTINUE;
}

bool game_event_from_sdl_keycode(const SDL_Keycode code, game_event *event)
{
    switch (code) {
    case SDLK_DOWN:
        *event = GAME_EVENT_KEY_DOWN;
        return true;
    case SDLK_UP:
        *event = GAME_EVENT_KEY_UP;
        return true;
    case SDLK_LEFT:
        *event = GAME_EVENT_KEY_LEFT;
        return true;
    case SDLK_RIGHT:
        *event = GAME_EVENT_KEY_RIGHT;
        return true;
    }
    return false;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    engine *engine = appstate;
    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;
    }
    if (event->type == SDL_EVENT_KEY_DOWN) {
        game_event e;
        if (!(game_event_from_sdl_keycode(event->key.key, &e))) {
            SDL_Log("Invalid key %d", event->key.key);
            return SDL_APP_CONTINUE;
        }
        engine_handle_event(engine, e);
    }
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate)
{
    engine *engine = appstate;
    if (!engine_update(engine)) {
        return SDL_APP_SUCCESS;
    }

    engine_render(engine, g_renderer);
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    (void)result;
    engine *engine = appstate;
    engine_free(engine);
    SDL_GL_DestroyContext(g_context);
}