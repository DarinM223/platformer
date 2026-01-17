#include <GL/glew.h>

#include "engine.h"
#include <GL/gl.h>
#include <SDL3/SDL.h>

void engine_init(engine *e)
{
    e->program_id = glCreateProgram();
}

bool engine_update(engine *e)
{
    (void)e;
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

void engine_free(engine *e)
{
    glDeleteProgram(e->program_id);
}