#include <GL/glew.h>

#include "bitset.h"
#include "ecs.h"
#include "engine.h"
#include "shader.h"
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <stddef.h>
#include <stdint.h>

#define MIN(X, Y) ((X) < (Y) ? (X) : (Y))
#define MAX(X, Y) ((X) > (Y) ? (X) : (Y))

#define TILE_WIDTH 32
#define TILE_HEIGHT 32

const int32_t mapping[][2] = {
    ['G'] = {0, 32},  ['['] = {0, 96},   [']'] = {128, 96}, ['='] = {64, 224},
    ['D'] = {64, 96}, ['~'] = {416, 32}, ['w'] = {416, 96}, ['^'] = {736, 32},
};

int tilemap_load(components *c, char const *tile_path, char const *map_path,
                 int32_t tile_width, int32_t tile_height)
{
    SDL_Surface *surface = IMG_Load(tile_path);
    if (!surface) {
        return 1;
    }

    FILE *fp = fopen(map_path, "rb");
    if (!fp) {
        SDL_DestroySurface(surface);
        return 1;
    }
    char buf[256];
    size_t tile_idx = 0;
    float x = 0;
    float y = 0;
    while (fgets(buf, 256, fp)) {
        // Load sprites from surface at the given location.
        for (size_t i = 0; i < strlen(buf); ++i) {
            char tile = buf[i];
            int32_t sprite_x, sprite_y;
            if (tile == ' ') {
                continue;
            } else if (tile == '\r' || tile == '\n') {
                break;
            }
            printf("Tile: %c\n", tile);
            // Load tile sprite rect from tile number.
            // If tile doesn't exist (both zeroed), then skip the tile.
            if ((sprite_x = mapping[(int32_t)tile][0]) &&
                (sprite_y = mapping[(int32_t)tile][1]) &&
                bitset_next_unset_bit(&c->position_bits, &tile_idx)) {
                bitset_set(&c->position_bits, tile_idx);
                c->position_list[tile_idx] =
                    (position){.x = x, .y = y, .vel_x = 0, .vel_y = 0};
                c->sprite_list[tile_idx] = (struct sprite){
                    .image = surface,
                    .clip = {.x = sprite_x,
                             .y = sprite_y,
                             .w = tile_width,
                             .h = tile_height},
                };
                bitset_set(&c->sprite_bits, tile_idx);
            }
            x += tile_width;
        }
        x = 0;
        y += tile_height;
    }
    fclose(fp);
    return 0;
}

game_error engine_init(engine *e)
{
    e->program_id = glCreateProgram();
    // todo: load assets and shaders
    game_error err = GAME_SUCCESS;

    GLuint vertex, fragment;
    char *vertex_code = NULL, *fragment_code = NULL;
    if (!(vertex_code = shader_alloc("./shaders/simple.vert")) ||
        !(fragment_code = shader_alloc("./shaders/simple.frag"))) {
        printf("Error opening file\n");
        err = GAME_ERROR_FILE;
        goto cleanup_shader;
    }
    err = shader_compile(vertex_code, fragment_code, &vertex, &fragment);
cleanup_shader:
    free(fragment_code);
    free(vertex_code);

    if (!err) {
        err = tilemap_load(&g_components, "resources/tiles.jpg",
                           "resources/map1.txt", TILE_WIDTH, TILE_HEIGHT);
    }

    // create player
    size_t player_idx = 0;
    if (bitset_next_unset_bit(&g_components.position_bits, &player_idx)) {
        bitset_set(&g_components.position_bits, player_idx);
        g_components.position_list[player_idx] =
            (position){.x = 300, .y = 300, .vel_x = 0, .vel_y = 0};
        bitset_set(&g_components.player_bits, player_idx);
        bitset_set(&g_components.gravity_bits, player_idx);
    }

    // create camera
    size_t camera_idx = 0;
    if (bitset_next_unset_bit(&g_components.position_bits, &camera_idx)) {
        bitset_set(&g_components.position_bits, camera_idx);
        g_components.position_list[camera_idx] =
            (position){.x = 300, .y = 300, .vel_x = 0, .vel_y = 0};
        e->camera_idx = camera_idx;
    }

    size_t const row_size = 7;
    for (size_t i = 0; i < 10; i++) {
        size_t rect_idx = 0;
        if (bitset_next_unset_bit(&g_components.position_bits, &rect_idx)) {
            bitset_set(&g_components.position_bits, rect_idx);
            // Randomly set a rectangle to have gravity.
            if (SDL_rand(3) == 0) {
                bitset_set(&g_components.gravity_bits, rect_idx);
            }
            size_t x = i % row_size;
            size_t y = i / row_size;
            g_components.position_list[rect_idx] =
                (position){.x = x * 100, .y = y * 100, .vel_x = 0, .vel_y = 0};
        }
    }
    return err;
}

void player_system(engine *e, components *c, uint32_t dt)
{
    (void)dt;
    position *camera = &g_components.position_list[e->camera_idx];
    bool jump = e->events[GAME_EVENT_KEY_A];
    e->events[GAME_EVENT_KEY_A] = false;
    COMPONENT_FOREACH(c, player, position, item)
    {
        // Get velocity from keyboard and set the velocity of all player
        // components.
        item->vel_x = e->events[GAME_EVENT_KEY_LEFT]    ? -0.5
                      : e->events[GAME_EVENT_KEY_RIGHT] ? 0.5
                                                        : 0.;
        // Jump if not jumping already.
        // TODO: turn off jumping flag when colliding the lower part
        // of the sprite with an object.
        if (jump && !bitset_get(&c->jumping_bits, _i_)) {
            bitset_set(&c->jumping_bits, _i_);
            item->vel_y = -2.5;
        }
        camera->vel_x = item->vel_x;
        camera->vel_y = item->vel_y;
    }
}

void gravity_system(components *c, uint32_t dt)
{
    float const dv = 9.8 / 1000;
    COMPONENT_FOREACH(c, gravity, position, item)
    {
        item->vel_y += dv * dt;
    }
}

void general_system(engine *e, components *c, uint32_t dt)
{
    COMPONENT_FOREACH(c, position, position, item)
    {
        item->x += item->vel_x * dt;
        item->x = MAX(0, MIN(item->x, e->window_width));
        item->y += item->vel_y * dt;
        if (item->y > e->window_height) {
            bitset_set_to_value(&c->jumping_bits, _i_, false);
        }
        item->y = MAX(0, MIN(item->y, e->window_height));
    }
}

bool engine_update(engine *e, uint32_t dt)
{
    player_system(e, &g_components, dt);
    gravity_system(&g_components, dt);
    general_system(e, &g_components, dt);
    return true;
}

void engine_handle_event(engine *e, game_event event, bool keyup)
{
    e->events[event] = keyup;
}

void engine_render(engine *e, SDL_Renderer *renderer)
{
    position camera = g_components.position_list[e->camera_idx];
    glUseProgram(e->program_id);
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(renderer);
    COMPONENT_FOREACH(&g_components, position, position, item)
    {
        SDL_FRect rect = {.x = item->x - camera.x + (float)e->window_width / 2,
                          .y = item->y - camera.y + (float)e->window_height / 2,
                          .w = 50,
                          .h = 50};
        if (_i_ == e->camera_idx) {
            continue;
        }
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