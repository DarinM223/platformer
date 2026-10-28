#include <GL/glew.h>

#include "bitset.h"
#include "ecs.h"
#include "engine.h"
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include <stdint.h>

char *shader_alloc(char const *path)
{
    long size = -1L;
    char *shader = NULL;
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        return NULL;
    }
    if (fseek(fp, 0L, SEEK_END)) {
        goto cleanup_fp;
    }
    size = ftell(fp);
    if (size == -1L || fseek(fp, 0L, SEEK_SET) ||
        !(shader = malloc(size + 1))) {
        goto cleanup_fp;
    }
    long num_read = fread(shader, sizeof(*shader), size + 1, fp);
    if (num_read != size) {
        free(shader);
        shader = NULL;
    }
    shader[size] = '\0';
cleanup_fp:
    fclose(fp);
    return shader;
}

game_error shader_compile(char const *vertex_code, char const *fragment_code,
                          GLuint *vertex_out, GLuint *fragment_out)
{
    game_error err = GAME_SUCCESS;
    int success;
    char info_log[512];
    GLuint vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vertex_code, NULL);
    glCompileShader(vertex);
    if (glGetShaderiv(vertex, GL_COMPILE_STATUS, &success), !success) {
        glGetShaderInfoLog(vertex, 512, NULL, info_log);
        printf("Error compiling vertex shader: %s\n", info_log);
        err = GAME_ERROR_COMPILE_SHADERS;
        goto cleanup_vertex;
    }

    GLuint fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fragment_code, NULL);
    glCompileShader(fragment);
    if (glGetShaderiv(fragment, GL_COMPILE_STATUS, &success), !success) {
        glGetShaderInfoLog(fragment, 512, NULL, info_log);
        printf("Error compiling fragment shader: %s\n", info_log);
        err = GAME_ERROR_COMPILE_SHADERS;
        goto cleanup_fragment;
    }

    *vertex_out = vertex;
    *fragment_out = fragment;
    return err;
cleanup_fragment:
    glDeleteShader(fragment);
cleanup_vertex:
    glDeleteShader(vertex);
    return err;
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

    // create player
    size_t player_idx = 0;
    if (bitset_next_unset_bit(&g_components.position_bits, &player_idx)) {
        bitset_set(&g_components.position_bits, player_idx);
        g_components.position_list[player_idx] =
            (position){.x = 300, .y = 300, .vel_x = 0, .vel_y = 0};
        bitset_set(&g_components.player_bits, player_idx);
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

void player_system(components *c, float vel_x, float vel_y, uint32_t dt)
{
    (void)dt;
    COMPONENT_FOREACH(c, player, position, item)
    {
        item->vel_x = vel_x;
        item->vel_y = vel_y;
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

void general_system(components *c, uint32_t dt)
{
    COMPONENT_FOREACH(c, position, position, item)
    {
        item->x += item->vel_x * dt;
        item->y += item->vel_y * dt;
    }
}

bool engine_update(engine *e, uint32_t dt)
{
    // Get velocity from keyboard and set the velocity of all player components.
    float const velocity = 0.5;
    float vel_x = e->events[GAME_EVENT_KEY_LEFT]    ? -velocity
                  : e->events[GAME_EVENT_KEY_RIGHT] ? velocity
                                                    : 0;
    float vel_y = e->events[GAME_EVENT_KEY_UP]     ? -velocity
                  : e->events[GAME_EVENT_KEY_DOWN] ? velocity
                                                   : 0;
    player_system(&g_components, vel_x, vel_y, dt);
    gravity_system(&g_components, dt);
    general_system(&g_components, dt);
    return true;
}

void engine_handle_event(engine *e, game_event event, bool keyup)
{
    e->events[event] = keyup;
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