#ifndef SHADER_H
#define SHADER_H

#include <GL/gl.h>
#include <stdbool.h>

char *shader_alloc(char const *path);
bool shader_compile(char const *vertex_code, char const *fragment_code,
                    GLuint *vertex_out, GLuint *fragment_out);

#endif // SHADER_H