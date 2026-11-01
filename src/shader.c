#include "shader.h"
#include <GLES2/gl2.h>
#include <stdio.h>
#include <stdlib.h>

char *shader_alloc(char const *path)
{
    int64_t size = -1L;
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
    int64_t num_read = fread(shader, sizeof(*shader), size + 1, fp);
    if (num_read != size) {
        free(shader);
        shader = NULL;
    }
    shader[size] = '\0';
cleanup_fp:
    fclose(fp);
    return shader;
}

bool shader_compile(char const *vertex_code, char const *fragment_code,
                    GLuint *vertex_out, GLuint *fragment_out)
{
    int32_t success;
    char info_log[512];
    GLuint vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vertex_code, NULL);
    glCompileShader(vertex);
    if (glGetShaderiv(vertex, GL_COMPILE_STATUS, &success), !success) {
        glGetShaderInfoLog(vertex, 512, NULL, info_log);
        printf("Error compiling vertex shader: %s\n", info_log);
        goto cleanup_vertex;
    }

    GLuint fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fragment_code, NULL);
    glCompileShader(fragment);
    if (glGetShaderiv(fragment, GL_COMPILE_STATUS, &success), !success) {
        glGetShaderInfoLog(fragment, 512, NULL, info_log);
        printf("Error compiling fragment shader: %s\n", info_log);
        goto cleanup_fragment;
    }

    *vertex_out = vertex;
    *fragment_out = fragment;
    return success;
cleanup_fragment:
    glDeleteShader(fragment);
cleanup_vertex:
    glDeleteShader(vertex);
    return success;
}
