#include <GL/glew.h>

#include "bitset.h"
#include "ecs.h"
#include "engine.h"
#include "shader.h"
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#define MIN(X, Y) ((X) < (Y) ? (X) : (Y))
#define MAX(X, Y) ((X) > (Y) ? (X) : (Y))

#define TILE_WIDTH 42
#define TILE_HEIGHT 42

const int32_t mapping[][2] = {
    ['G'] = {2, 45},    ['['] = {518, 138}, [']'] = {0, 138},
    ['='] = {236, 493}, ['D'] = {98, 305},  ['~'] = {565, 45},
    ['w'] = {565, 90},  ['^'] = {1028, 45},
};

int tilemap_load(components *c, SDL_Texture *texture, char const *map_path,
                 int32_t tile_width, int32_t tile_height)
{
    FILE *fp = fopen(map_path, "rb");
    if (!fp) {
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
            if (tile == ' ') {
                continue;
            } else if (tile == '\r' || tile == '\n') {
                break;
            }
            int32_t sprite_x = mapping[(int32_t)tile][0];
            int32_t sprite_y = mapping[(int32_t)tile][1];
            // Load tile sprite rect from tile number.
            // If tile doesn't exist (both zeroed), then skip the tile.
            if ((sprite_x || sprite_y) &&
                bitset_next_unset_bit(&c->position_bits, &tile_idx)) {
                bitset_set(&c->position_bits, tile_idx);
                c->position_list[tile_idx] = (position){.x = x, .y = y};
                c->sprite_list[tile_idx] = (struct sprite){
                    .texture = texture,
                    .clip = {.x = sprite_x,
                             .y = sprite_y,
                             .w = tile_width,
                             .h = tile_height},
                };
                c->rect_collider_list[tile_idx] = (rect_collider){
                    .x = 0, .y = 0, .w = tile_width, .h = tile_height};
                bitset_set(&c->sprite_bits, tile_idx);
                bitset_set(&c->rect_collider_bits, tile_idx);
            }
            x += tile_width;
        }
        x = 0;
        y += tile_height;
    }
    fclose(fp);
    return 0;
}

game_error engine_init(engine *e, SDL_Renderer *renderer)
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
    err = !shader_compile(vertex_code, fragment_code, &vertex, &fragment);
cleanup_shader:
    free(fragment_code);
    free(vertex_code);

    SDL_Surface *surface = IMG_Load("resources/tiles.jpg");
    if (!surface) {
        return GAME_ERROR_LOAD_SPRITESHEET;
    }
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    if (!texture) {
        return GAME_ERROR_LOAD_SPRITESHEET;
    }
    if (!SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST)) {
        fprintf(stderr, "SDL_SetTextureScaleMode: %s\n", SDL_GetError());
        return GAME_ERROR_LOAD_SPRITESHEET;
    }
    e->tilesheet = texture;

    if (!err) {
        printf("Loading tiles\n");
        if ((err = tilemap_load(&g_components, texture, "resources/map1.txt",
                                TILE_WIDTH, TILE_HEIGHT))) {
            SDL_DestroyTexture(texture);
            return GAME_ERROR_LOAD_TILEMAP;
        }
    }

    // create player
    size_t player_idx = 0;
    if (bitset_next_unset_bit(&g_components.position_bits, &player_idx)) {
        bitset_set(&g_components.position_bits, player_idx);
        g_components.position_list[player_idx] =
            (position){.x = 300, .y = -100};
        g_components.velocity_list[player_idx] = (velocity){.x = 0, .y = 0};
        bitset_set(&g_components.velocity_bits, player_idx);
        bitset_set(&g_components.player_bits, player_idx);
        bitset_set(&g_components.gravity_bits, player_idx);
        bitset_set(&g_components.sprite_bits, player_idx);
        bitset_set(&g_components.rect_collider_bits, player_idx);
        g_components.sprite_list[player_idx] = (sprite){
            .texture = e->tilesheet,
            .clip = {.x = 2, .y = 45, .w = TILE_WIDTH, .h = TILE_HEIGHT},
        };
        g_components.rect_collider_list[player_idx] =
            (rect_collider){.x = 0, .y = 0, .w = TILE_WIDTH, .h = TILE_HEIGHT};
    }

    // create camera
    size_t camera_idx = 0;
    if (bitset_next_unset_bit(&g_components.position_bits, &camera_idx)) {
        bitset_set(&g_components.position_bits, camera_idx);
        g_components.position_list[camera_idx] =
            (position){.x = 300, .y = -100};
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
                (position){.x = x * 100, .y = y * 100};
            g_components.velocity_list[rect_idx] = (velocity){.x = 0, .y = 0};
            bitset_set(&g_components.velocity_bits, rect_idx);
            bitset_set(&g_components.sprite_bits, rect_idx);
            bitset_set(&g_components.rect_collider_bits, rect_idx);
            g_components.sprite_list[rect_idx] = (sprite){
                .texture = NULL,
                .clip = {.w = TILE_WIDTH, .h = TILE_HEIGHT},
            };
            g_components.rect_collider_list[rect_idx] = (rect_collider){
                .x = 0, .y = 0, .w = TILE_WIDTH, .h = TILE_HEIGHT};
        }
    }
    return err;
}

void player_system(engine *e, components *c, uint32_t dt)
{
    (void)dt;
    velocity *vel_camera = &g_components.velocity_list[e->camera_idx];
    bool jump = e->events[GAME_EVENT_KEY_A];
    e->events[GAME_EVENT_KEY_A] = false;
    COMPONENT_FOREACH(c, player, velocity, velocity)
    {
        // Get velocity from keyboard and set the velocity of all player
        // components.
        velocity->x = e->events[GAME_EVENT_KEY_LEFT]    ? -0.5
                      : e->events[GAME_EVENT_KEY_RIGHT] ? 0.5
                                                        : 0.;
        // Jump if not jumping already.
        // TODO: turn off jumping flag when colliding the lower part
        // of the sprite with an object.
        if (jump && !bitset_get(&c->jumping_bits, _i_)) {
            bitset_set(&c->jumping_bits, _i_);
            velocity->y = -2.5;
        }
        vel_camera->x = velocity->x;
        vel_camera->y = velocity->y;
    }
}

void gravity_system(components *c, uint32_t dt)
{
    float const dv = 9.8 / 1000;
    COMPONENT_FOREACH(c, gravity, velocity, item)
    {
        item->y += dv * dt;
    }
}

void general_system(engine *e, components *c, uint32_t dt)
{
    COMPONENT_MANY_FOREACH(c, sprite1, rect_collider, position, velocity,
                           CMF_END)
    {
        size_t sprite1_id = _i_;
        sprite1.position->x = MAX(0, MIN(sprite1.position->x, e->window_width));
        sprite1.position->y = MIN(sprite1.position->y, e->window_height);

        // Apply movement one axis at a time, and keep both
        // the original position and the moved position for that
        // axis in order to detect which side you are moving from
        // so you can clamp the value at that axis.

        float dx = sprite1.velocity->x * dt;
        float target_x = sprite1.position->x + dx;
        COMPONENT_MANY_FOREACH(c, sprite2, rect_collider, position, CMF_END)
        {
            if (_i_ == sprite1_id) {
                continue;
            }

            bool overlaps_y =
                sprite1.position->y <
                    sprite2.position->y + sprite2.rect_collider->h &&
                sprite1.position->y + sprite1.rect_collider->h >
                    sprite2.position->y;
            if (!overlaps_y) {
                continue;
            }

            if (dx > 0 &&
                sprite1.position->x + sprite1.rect_collider->w <=
                    sprite2.position->x &&
                target_x + sprite1.rect_collider->w > sprite2.position->x) {
                // Started out from left side so clamp to left of collided
                // sprite.
                target_x = fminf(target_x, sprite2.position->x -
                                               sprite1.rect_collider->w);
            } else if (dx < 0 &&
                       sprite1.position->x >=
                           sprite2.position->x + sprite2.rect_collider->w &&
                       target_x <
                           sprite2.position->x + sprite2.rect_collider->w) {
                // Started out from right side so clamp to right of collided
                // sprite.
                target_x = fmaxf(target_x, sprite2.position->x +
                                               sprite2.rect_collider->w);
            }
        }
        // Apply x value clamped from all collisions back to the sprite.
        if (target_x != sprite1.position->x + dx) {
            sprite1.velocity->x = 0;
        }
        sprite1.position->x = target_x;

        float dy = sprite1.velocity->y * dt;
        float target_y = sprite1.position->y + dy;
        COMPONENT_MANY_FOREACH(c, sprite2, rect_collider, position, CMF_END)
        {
            if (_i_ == sprite1_id) {
                continue;
            }

            bool overlaps_x =
                sprite1.position->x <
                    sprite2.position->x + sprite2.rect_collider->w &&
                sprite1.position->x + sprite1.rect_collider->w >
                    sprite2.position->x;
            if (!overlaps_x) {
                continue;
            }

            if (dy > 0 &&
                sprite1.position->y + sprite1.rect_collider->h <=
                    sprite2.position->y &&
                target_y + sprite1.rect_collider->h > sprite2.position->y) {
                // Started out from top side so clamp to top of collided sprite.
                bitset_set_to_value(&c->jumping_bits, sprite1_id, false);
                target_y = fminf(target_y, sprite2.position->y -
                                               sprite1.rect_collider->h);
            } else if (dy < 0 &&
                       sprite1.position->y >=
                           sprite2.position->y + sprite2.rect_collider->h &&
                       target_y <
                           sprite2.position->y + sprite2.rect_collider->h) {
                // Started out from bottom side so clamp to bottom of collided
                // sprite.
                target_y = fmaxf(target_y, sprite2.position->y +
                                               sprite2.rect_collider->h);
            }
        }
        // Apply y value clamped from all collisions back to the sprite.
        if (target_y != sprite1.position->y + dy) {
            sprite1.velocity->y = 0;
        }
        sprite1.position->y = target_y;

        // Keep the camera synced to the moved player.
        if (bitset_get(&c->player_bits, sprite1_id)) {
            c->position_list[e->camera_idx].x = sprite1.position->x;
            c->position_list[e->camera_idx].y = sprite1.position->y;
        }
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
    COMPONENT_FOREACH(&g_components, sprite, sprite, item)
    {
        position pos = g_components.position_list[_i_];
        SDL_FRect rect = {.x = pos.x - camera.x + (float)e->window_width / 2,
                          .y = pos.y - camera.y + (float)e->window_height / 2,
                          .w = item->clip.w,
                          .h = item->clip.h};
        if (item->texture) {
            SDL_FRect clip = {0};
            SDL_RectToFRect(&item->clip, &clip);
            SDL_RenderTexture(renderer, item->texture, &clip, &rect);
        } else {
            SDL_SetRenderDrawColor(renderer, 0, 255, 0, SDL_ALPHA_OPAQUE);
            SDL_RenderFillRect(renderer, &rect);
        }
    }
    SDL_RenderPresent(renderer);
}

void engine_deinit(engine *e)
{
    SDL_DestroyTexture(e->tilesheet);
    glDeleteProgram(e->program_id);
}