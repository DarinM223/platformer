#include <GL/glew.h>

#include "bitset.h"
#include "ecs.h"
#include "engine.h"
#include "shader.h"
#include "tiles.h"
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#define PLAYER_WIDTH 42
#define PLAYER_HEIGHT 70
#define PLAYER_IDLE 0
#define PLAYER_WALKING_FRAMES 4
#define PLAYER_WALKING_DELAY 50
#define PLAYER_JUMPING 4
#define PLAYER_IN_AIR 5

static const SDL_FRect player_sprite_mapping[] = {
    // Movement frames
    [PLAYER_IDLE] = {108, 48, 140, 288},
    {428, 48, 614 - 428, 288},
    {772, 48, 948 - 772, 288},
    {1106, 48, 1304 - 1106, 288},
    [PLAYER_JUMPING] = {440, 400, 616 - 440, 297},
    [PLAYER_IN_AIR] = {776, 400, 960 - 776, 257},
};

static SDL_Texture *load_texture(char *const path, SDL_Renderer *renderer)
{
    SDL_Surface *surface = IMG_Load(path);
    if (!surface) {
        return NULL;
    }
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    if (!texture) {
        return NULL;
    }
    if (!SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST)) {
        fprintf(stderr, "SDL_SetTextureScaleMode: %s\n", SDL_GetError());
        SDL_DestroyTexture(texture);
        return NULL;
    }
    return texture;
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

    SDL_Texture *tile_texture = load_texture("resources/tiles.png", renderer);
    if (!tile_texture) {
        printf("Error loading tile texture!\n");
        return GAME_ERROR_LOAD_SPRITESHEET;
    }
    e->tilesheet = tile_texture;
    if (!err) {
        printf("Loading tiles\n");
        if ((err =
                 tilemap_load(&g_components, tile_texture, "resources/map1.txt",
                              TILE_WIDTH, TILE_HEIGHT))) {
            SDL_DestroyTexture(tile_texture);
            return GAME_ERROR_LOAD_TILEMAP;
        }
    }

    SDL_Texture *player_texture =
        load_texture("resources/character.png", renderer);
    if (!player_texture) {
        printf("Error loading player texture!\n");
        return GAME_ERROR_LOAD_SPRITESHEET;
    }
    e->player_spritesheet = player_texture;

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
        bitset_set(&g_components.rigid_bits, player_idx);
        g_components.sprite_list[player_idx] = (sprite){
            .texture = e->player_spritesheet,
            .clip = player_sprite_mapping[PLAYER_IDLE],
            .width = PLAYER_WIDTH,
            .height = PLAYER_HEIGHT,
        };
        g_components.rect_collider_list[player_idx] = (rect_collider){
            .x = 0, .y = 0, .w = PLAYER_WIDTH, .h = PLAYER_HEIGHT};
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
    for (size_t i = 0; i < 14; i++) {
        size_t rect_idx = 0;
        if (bitset_next_unset_bit(&g_components.position_bits, &rect_idx)) {
            bitset_set(&g_components.position_bits, rect_idx);
            bitset_set(&g_components.rigid_bits, rect_idx);
            // Randomly set a rectangle to have gravity.
            if (SDL_rand(3) == 0) {
                bitset_set(&g_components.gravity_bits, rect_idx);
                bitset_set(&g_components.pushable_bits, rect_idx);
            }
            float x = i % row_size;
            size_t y_i = i / row_size + 2;
            float y = (float)y_i;
            g_components.position_list[rect_idx] =
                (position){.x = x * 100, .y = -y * 100};
            g_components.velocity_list[rect_idx] = (velocity){.x = 0, .y = 0};
            bitset_set(&g_components.velocity_bits, rect_idx);
            bitset_set(&g_components.sprite_bits, rect_idx);
            bitset_set(&g_components.rect_collider_bits, rect_idx);
            g_components.sprite_list[rect_idx] = (sprite){
                .texture = NULL,
                .clip = {.w = TILE_WIDTH, .h = TILE_HEIGHT},
                .width = TILE_WIDTH,
                .height = TILE_HEIGHT,
            };
            g_components.rect_collider_list[rect_idx] = (rect_collider){
                .x = 0, .y = 0, .w = TILE_WIDTH, .h = TILE_HEIGHT};
        }
    }
    return err;
}

void player_system(engine *e, components *c, uint32_t dt)
{
    static size_t player_delay_frames = 0;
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
        if (bitset_get(&c->sprite_bits, _i_)) {
            sprite *sprite = &c->sprite_list[_i_];
            if (e->events[GAME_EVENT_KEY_LEFT] && !sprite->flipped) {
                sprite->flipped = true;
            } else if (e->events[GAME_EVENT_KEY_RIGHT] && sprite->flipped) {
                sprite->flipped = false;
            }
            if (velocity->y < 0) {
                sprite->key_frame = PLAYER_JUMPING;
            } else if (velocity->y > 0) {
                sprite->key_frame = PLAYER_IN_AIR;
            } else if (velocity->x != 0) {
                player_delay_frames =
                    (player_delay_frames + dt) % PLAYER_WALKING_DELAY;
                if (player_delay_frames == PLAYER_WALKING_DELAY - 1) {
                    sprite->key_frame =
                        (sprite->key_frame + 1) % PLAYER_WALKING_FRAMES;
                }
            } else {
                sprite->key_frame = PLAYER_IDLE;
            }
            sprite->clip = player_sprite_mapping[sprite->key_frame];
        }
        // Jump if not jumping already.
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

static void record_collision(components *c, size_t sprite1_id,
                             size_t sprite2_id, float pos, float target,
                             collision_direction dir)
{
    size_t collision_idx = 0;
    if (bitset_next_unset_bit(&g_components.position_bits, &collision_idx)) {
        bitset_set(&c->position_bits, collision_idx);
        bitset_set(&c->collides_with_bits, collision_idx);
        c->position_list[collision_idx] = (position){pos, target};
        c->collides_with_list[collision_idx] = (collides_with){
            .entity1 = sprite1_id, .entity2 = sprite2_id, .direction = dir};
    }
}

// Recurses over groups of chained collisions, emitting collision entities in
// bottom up order. This allows for pushable entities where the x coordinate
// is clamped from the furthest block first which clamps the rest of the group.
static void move_entity_x(components *c, size_t sprite1_id, float dx, float *x,
                          float y, float w, float h, float target_x,
                          bitset_t *visited, size_t steps)
{
    bitset_set(visited, sprite1_id);
    bool collided = false;
    COMPONENT_MANY_FOREACH(c, sprite2, rect_collider, position, CMF_END)
    {
        size_t sprite2_id = _i_;
        if (sprite2_id == sprite1_id) {
            continue;
        }

        bool overlaps_y = y < sprite2.position->y + sprite2.rect_collider->h &&
                          y + h > sprite2.position->y;
        if (overlaps_y) {
            if (dx > 0 && *x + w <= sprite2.position->x &&
                target_x + w > sprite2.position->x) {
                if (bitset_get(&c->pushable_bits, sprite2_id) &&
                    !bitset_get(visited, sprite2_id)) {
                    float target_x2 = sprite2.position->x + dx;
                    move_entity_x(c, sprite2_id, dx, &sprite2.position->x,
                                  sprite2.position->y, sprite2.rect_collider->w,
                                  sprite2.rect_collider->h, target_x2, visited,
                                  steps + 1);
                }
                record_collision(c, sprite1_id, sprite2_id, *x, target_x,
                                 COLLIDE_LEFT);
                collided = true;
            } else if (dx < 0 &&
                       *x >= sprite2.position->x + sprite2.rect_collider->w &&
                       target_x <
                           sprite2.position->x + sprite2.rect_collider->w) {
                if (bitset_get(&c->pushable_bits, sprite2_id) &&
                    !bitset_get(visited, sprite2_id)) {
                    float target_x2 = sprite2.position->x + dx;
                    move_entity_x(c, sprite2_id, dx, &sprite2.position->x,
                                  sprite2.position->y, sprite2.rect_collider->w,
                                  sprite2.rect_collider->h, target_x2, visited,
                                  steps + 1);
                }
                record_collision(c, sprite1_id, sprite2_id, *x, target_x,
                                 COLLIDE_RIGHT);
                collided = true;
            }
        }
    }
    if (!collided) {
        *x = target_x;
    }
}

void rectangle_collision_system_x(components *c, uint32_t dt)
{
    COMPONENT_MANY_FOREACH(c, sprite1, rect_collider, position, velocity,
                           CMF_END)
    {
        size_t sprite1_id = _i_;
        float dx = sprite1.velocity->x * dt;
        float *x = &sprite1.position->x;
        float target_x = *x + dx;
        bitset_clear(&c->visited_bits);
        move_entity_x(c, sprite1_id, dx, x, sprite1.position->y,
                      sprite1.rect_collider->w, sprite1.rect_collider->h,
                      target_x, &c->visited_bits, 0);
    }
}

void resolve_rigid_system_x(components *c)
{
    COMPONENT_MANY_FOREACH(c, collision, collides_with, position, CMF_END)
    {
        size_t entity1 = collision.collides_with->entity1;
        size_t entity2 = collision.collides_with->entity2;
        position *sprite1_pos = &c->position_list[entity1];
        if (!bitset_get(&c->rigid_bits, entity1) ||
            !bitset_get(&c->rigid_bits, entity2)) {
            sprite1_pos->x = collision.position->y;
            continue;
        }
        rect_collider sprite1_rect = c->rect_collider_list[entity1];
        position *sprite2_pos = &c->position_list[entity2];
        rect_collider sprite2_rect = c->rect_collider_list[entity2];
        c->velocity_list[entity1].x = 0;
        if (collision.collides_with->direction == COLLIDE_LEFT) {
            // Started out from left side so clamp to left of collided
            // sprite.
            sprite1_pos->x =
                fminf(sprite1_pos->x, sprite2_pos->x - sprite1_rect.w);
        } else if (collision.collides_with->direction == COLLIDE_RIGHT) {
            // Started out from right side so clamp to right of collided
            // sprite.
            sprite1_pos->x =
                fmaxf(sprite1_pos->x, sprite2_pos->x + sprite2_rect.w);
        }
        bitset_set_to_value(&c->position_bits, _i_, false);
        bitset_set_to_value(&c->collides_with_bits, _i_, false);
    }
}

void rectangle_collision_system_y(components *c, uint32_t dt)
{
    COMPONENT_MANY_FOREACH(c, sprite1, rect_collider, position, velocity,
                           CMF_END)
    {
        size_t sprite1_id = _i_;
        float dy = sprite1.velocity->y * dt;
        float x = sprite1.position->x;
        float y = sprite1.position->y;
        float target_y = sprite1.position->y + dy;
        bool collided = false;
        COMPONENT_MANY_FOREACH(c, sprite2, rect_collider, position, CMF_END)
        {
            size_t sprite2_id = _i_;
            if (sprite2_id == sprite1_id) {
                continue;
            }

            bool overlaps_x =
                x < sprite2.position->x + sprite2.rect_collider->w &&
                x + sprite1.rect_collider->w > sprite2.position->x;
            if (overlaps_x) {
                if (dy > 0 &&
                    y + sprite1.rect_collider->h <= sprite2.position->y &&
                    target_y + sprite1.rect_collider->h > sprite2.position->y) {
                    record_collision(c, sprite1_id, sprite2_id, y, target_y,
                                     COLLIDE_UP);
                    collided = true;
                } else if (dy < 0 &&
                           y >=
                               sprite2.position->y + sprite2.rect_collider->h &&
                           target_y <
                               sprite2.position->y + sprite2.rect_collider->h) {
                    record_collision(c, sprite1_id, sprite2_id, y, target_y,
                                     COLLIDE_DOWN);
                    collided = true;
                }
            }
        }
        if (!collided) {
            sprite1.position->y = target_y;
        }
    }
}

void resolve_rigid_system_y(components *c)
{
    COMPONENT_MANY_FOREACH(c, collision, collides_with, position, CMF_END)
    {
        size_t entity1 = collision.collides_with->entity1;
        size_t entity2 = collision.collides_with->entity2;
        position *sprite1_pos = &c->position_list[entity1];
        // if (!bitset_get(&c->rigid_bits, entity1) ||
        //     !bitset_get(&c->rigid_bits, entity2)) {
        //     sprite1_pos->y = collision.position->y;
        //     goto end;
        // }
        rect_collider sprite1_rect = c->rect_collider_list[entity1];
        position *sprite2_pos = &c->position_list[entity2];
        rect_collider sprite2_rect = c->rect_collider_list[entity2];
        c->velocity_list[entity1].y = 0;
        if (collision.collides_with->direction == COLLIDE_UP) {
            // Started out from top side so clamp to top of collided
            // sprite.
            sprite1_pos->y = sprite2_pos->y - sprite1_rect.h;
            bitset_set_to_value(&c->jumping_bits, entity1, false);
        } else if (collision.collides_with->direction == COLLIDE_DOWN) {
            // Started out from bottom side so clamp to bottom of
            // collided sprite.
            sprite1_pos->y = sprite2_pos->y + sprite2_rect.h;
        }
        // end:
        bitset_set_to_value(&c->position_bits, _i_, false);
        bitset_set_to_value(&c->collides_with_bits, _i_, false);
    }
}

void camera_follow_system(engine *e, components *c)
{
    COMPONENT_FOREACH(c, player, position, position)
    {
        c->position_list[e->camera_idx] = *position;
    }
}

bool engine_update(engine *e, uint32_t dt)
{
    player_system(e, &g_components, dt);
    gravity_system(&g_components, dt);
    rectangle_collision_system_x(&g_components, dt);
    resolve_rigid_system_x(&g_components);
    rectangle_collision_system_y(&g_components, dt);
    resolve_rigid_system_y(&g_components);
    camera_follow_system(e, &g_components);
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
    SDL_SetRenderDrawColor(renderer, 135, 206, 235, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(renderer);
    COMPONENT_MANY_FOREACH(&g_components, item, position, sprite, CMF_END)
    {
        SDL_FRect rect = {
            .x = item.position->x - camera.x + (float)e->window_width / 2,
            .y = item.position->y - camera.y + (float)e->window_height / 2,
            .w = item.sprite->width,
            .h = item.sprite->height,
        };
        if (item.sprite->texture) {
            if (item.sprite->flipped) {
                SDL_RenderTextureRotated(renderer, item.sprite->texture,
                                         &item.sprite->clip, &rect, 0, NULL,
                                         SDL_FLIP_HORIZONTAL);
            } else {
                SDL_RenderTexture(renderer, item.sprite->texture,
                                  &item.sprite->clip, &rect);
            }
        } else {
            SDL_SetRenderDrawColor(renderer, 0, 255, 0, SDL_ALPHA_OPAQUE);
            SDL_RenderFillRect(renderer, &rect);
        }
    }
    SDL_RenderPresent(renderer);
}

void engine_deinit(engine *e)
{
    if (e->tilesheet) SDL_DestroyTexture(e->tilesheet);
    if (e->player_spritesheet) SDL_DestroyTexture(e->player_spritesheet);
    glDeleteProgram(e->program_id);
}