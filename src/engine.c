#include <GL/glew.h>

#include "engine.h"
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include <stdint.h>

void engine_init(engine *e)
{
    e->program_id = glCreateProgram();
    // todo: load assets and shaders
}

bool engine_update(engine *e, uint32_t dt)
{
    (void)e;
    (void)dt;
    return true;
}

void engine_handle_event(engine *e, game_event event)
{
    (void)e;
    (void)event;
}

void engine_render(engine *e, SDL_Renderer *renderer)
{
    glUseProgram(e->program_id);
    SDL_RenderClear(renderer);
    SDL_RenderPresent(renderer);
}

void engine_deinit(engine *e)
{
    glDeleteProgram(e->program_id);
}