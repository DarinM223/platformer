#ifndef ENGINE_H
#define ENGINE_H

#include <stdbool.h>
#include <stdint.h>

struct SDL_Renderer;

typedef struct engine {
    uint32_t program_id;
} engine;

void engine_init(engine *e);
bool engine_update(engine *e);
void engine_render(engine *e, struct SDL_Renderer *renderer);
void engine_free(engine *e);

#endif // ENGINE_H