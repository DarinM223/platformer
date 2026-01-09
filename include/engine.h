#ifndef ENGINE_H
#define ENGINE_H

#include <stdbool.h>

struct SDL_Renderer;

typedef struct engine {
    int data;
} engine;

void engine_init(engine *e);
bool engine_update(engine *e);
void engine_render(engine *e, struct SDL_Renderer *renderer);
void engine_free(engine *e);

#endif // ENGINE_H