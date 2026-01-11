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

void engine_render(engine *e, SDL_Renderer *renderer)
{
    (void)e;
    SDL_RenderClear(renderer);
    SDL_RenderPresent(renderer);
}

void engine_free(engine *e)
{
    (void)e;
}