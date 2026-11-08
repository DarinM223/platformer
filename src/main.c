#include <GL/glew.h>

#include "SDL3/SDL_events.h"
#include "engine.h"
#include <stdio.h>
#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

static SDL_Window *g_window = NULL;
static SDL_Renderer *g_renderer = NULL;
static SDL_GLContext g_context = NULL;
static uint64_t g_lasttime = 0;

#define WINDOW_INIT_WIDTH 640
#define WINDOW_INIT_HEIGHT 480

SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[])
{
    (void)argc, (void)argv;

    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_CreateWindowAndRenderer("Hello", WINDOW_INIT_WIDTH,
                                     WINDOW_INIT_HEIGHT, flags, &g_window,
                                     &g_renderer) ||
        !(g_context = SDL_GL_CreateContext(g_window)) ||
        !SDL_GL_MakeCurrent(g_window, g_context)) {
        return SDL_APP_FAILURE;
    }

    glewExperimental = true;
    GLenum glew_error = glewInit();
    if (glew_error != GLEW_OK) {
        printf("Error initializing GLEW: %s\n", glewGetErrorString(glew_error));
        return SDL_APP_FAILURE;
    }

    g_lasttime = SDL_GetTicks();

    static engine engine = {.window_width = WINDOW_INIT_WIDTH,
                            .window_height = WINDOW_INIT_HEIGHT};
    engine_init(&engine, g_renderer);
    *appstate = &engine;
    return SDL_APP_CONTINUE;
}

bool game_event_from_sdl_keycode(SDL_Keycode const code, game_event *event)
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
    case SDLK_Z:
        *event = GAME_EVENT_KEY_A;
        return true;
    case SDLK_X:
        *event = GAME_EVENT_KEY_B;
        return true;
    }
    return false;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    engine *engine = appstate;
    switch (event->type) {
    case SDL_EVENT_QUIT:
        return SDL_APP_SUCCESS;
    case SDL_EVENT_KEY_UP:
    case SDL_EVENT_KEY_DOWN: {
        game_event e;
        if (event->key.key == SDLK_ESCAPE) {
            return SDL_APP_SUCCESS;
        }
        if (!(game_event_from_sdl_keycode(event->key.key, &e))) {
            SDL_Log("Invalid key %d", event->key.key);
            return SDL_APP_CONTINUE;
        }
        engine_handle_event(engine, e, event->type == SDL_EVENT_KEY_DOWN);
        return SDL_APP_CONTINUE;
    }
    case SDL_EVENT_WINDOW_RESIZED: {
        engine->window_width = event->window.data1;
        engine->window_height = event->window.data2;
        return SDL_APP_CONTINUE;
    }
    default:
        return SDL_APP_CONTINUE;
    }
}

SDL_AppResult SDL_AppIterate(void *appstate)
{
    engine *engine = appstate;

    uint64_t currtime = SDL_GetTicks();
    uint32_t dt = currtime - g_lasttime;
    g_lasttime = currtime;
    if (!engine_update(engine, dt)) {
        return SDL_APP_SUCCESS;
    }

    engine_render(engine, g_renderer);
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    (void)result;
    engine *engine = appstate;
    engine_deinit(engine);
    SDL_GL_DestroyContext(g_context);
}