#ifndef ENGINE_H
#define ENGINE_H

#include <SDL3/SDL.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MIN(X, Y) ((X) < (Y) ? (X) : (Y))
#define MAX(X, Y) ((X) > (Y) ? (X) : (Y))

struct SDL_Renderer;

typedef enum game_error {
    GAME_SUCCESS = 0,
    GAME_ERROR_FILE,
    GAME_ERROR_COMPILE_SHADERS,
    GAME_ERROR_LOAD_SPRITESHEET,
    GAME_ERROR_LOAD_TILEMAP,
} game_error;

typedef enum game_event {
    GAME_EVENT_KEY_LEFT,
    GAME_EVENT_KEY_RIGHT,
    GAME_EVENT_KEY_UP,
    GAME_EVENT_KEY_DOWN,
    GAME_EVENT_KEY_A,
    GAME_EVENT_KEY_B,
    GAME_EVENT_SIZE,
} game_event;

typedef struct engine {
    uint32_t program_id;
    int32_t window_width;
    int32_t window_height;
    size_t camera_idx;
    SDL_Texture *tilesheet;
    SDL_Texture *player_spritesheet;
    bool events[GAME_EVENT_SIZE];
} engine;

game_error engine_init(engine *e, struct SDL_Renderer *renderer);
bool engine_update(engine *e, uint32_t dt);
void engine_handle_event(engine *e, game_event event, bool keyup);
void engine_render(engine *e, struct SDL_Renderer *renderer);
void engine_deinit(engine *e);

#endif // ENGINE_H