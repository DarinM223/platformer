#include <GL/glew.h>

#include "bitset.h"
#include "ecs.h"
#include "engine.h"
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include <stdint.h>

void engine_init(engine *e)
{
    e->program_id = glCreateProgram();
    // todo: load assets and shaders

    // player is first element
    bitset_set(&g_components.position_bits, 0);
    g_components.position_list[0] =
        (position){.x = 100, .y = 100, .vel_x = 0, .vel_y = 0};
    bitset_set(&g_components.player_bits, 0);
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
    switch (event) {
    case GAME_EVENT_KEY_LEFT:
        COMPONENT_FOREACH(&g_components, player, position, item)
        {
            item->x--;
        }
        break;
    case GAME_EVENT_KEY_RIGHT:
        COMPONENT_FOREACH(&g_components, player, position, item)
        {
            item->x++;
        }
        break;
    case GAME_EVENT_KEY_UP:
        COMPONENT_FOREACH(&g_components, player, position, item)
        {
            item->y--;
        }
        break;
    case GAME_EVENT_KEY_DOWN:
        COMPONENT_FOREACH(&g_components, player, position, item)
        {
            item->y++;
        }
        break;
    case GAME_EVENT_KEY_A:
        break;
    case GAME_EVENT_KEY_B:
        break;
    }
}

void engine_render(engine *e, SDL_Renderer *renderer)
{
    glUseProgram(e->program_id);
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(renderer);
    COMPONENT_FOREACH(&g_components, position, position, item)
    {
        // TODO: just iterate over player bits like in handle_event
        if (bitset_get(&g_components.player_bits, _i_)) {
            SDL_FRect rect = {.x = item->x, .y = item->y, .w = 50, .h = 50};
            SDL_SetRenderDrawColor(renderer, 0, 0, 255, SDL_ALPHA_OPAQUE);
            SDL_RenderFillRect(renderer, &rect);
        }
    }
    SDL_RenderPresent(renderer);
}

void engine_deinit(engine *e)
{
    glDeleteProgram(e->program_id);
}