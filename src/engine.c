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

    // create player
    size_t player_idx = 0;
    if (bitset_next_unset_bit(&g_components.position_bits, &player_idx)) {
        bitset_set(&g_components.position_bits, player_idx);
        g_components.position_list[player_idx] =
            (position){.x = 300, .y = 300, .vel_x = 0, .vel_y = 0};
        bitset_set(&g_components.player_bits, player_idx);
    }

    const size_t row_size = 7;
    for (size_t i = 0; i < 10; i++) {
        size_t rect_idx = 0;
        if (bitset_next_unset_bit(&g_components.position_bits, &rect_idx)) {
            bitset_set(&g_components.position_bits, rect_idx);
            size_t x = i % row_size;
            size_t y = i / row_size;
            g_components.position_list[rect_idx] =
                (position){.x = x * 100, .y = y * 100, .vel_x = 0, .vel_y = 0};
        }
    }
}

void player_system(components *c)
{
    (void)c;
}

bool engine_update(engine *e, uint32_t dt)
{
    (void)e;
    (void)dt;
    player_system(&g_components);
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
        SDL_FRect rect = {.x = item->x, .y = item->y, .w = 50, .h = 50};
        if (bitset_get(&g_components.player_bits, _i_)) {
            SDL_SetRenderDrawColor(renderer, 0, 0, 255, SDL_ALPHA_OPAQUE);
        } else {
            SDL_SetRenderDrawColor(renderer, 0, 255, 0, SDL_ALPHA_OPAQUE);
        }
        SDL_RenderFillRect(renderer, &rect);
    }
    SDL_RenderPresent(renderer);
}

void engine_deinit(engine *e)
{
    glDeleteProgram(e->program_id);
}