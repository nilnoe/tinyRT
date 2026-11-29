#ifndef CORE_H
#define CORE_H

#include <stdio.h>
#include <stdlib.h>
#include <float.h>
#include <limits.h>

#include <SDL3/SDL.h>

#include "la.h"
#include "scene.h"

typedef struct {
    Vec3f o, v; // origin and direction(v) of the ray;
    float    t;
} Ray;

typedef struct {
    SDL_Window              *window;
    SDL_Renderer          *renderer;
    SDL_Texture            *texture;
    Uint32                  *buffer;
    const Scene              *scene;
    Camera                   camera;
    const Sphere           *spheres;
    int               spheres_count;
    const Light             *lights;
    int                 light_count;
    int window_width, window_height;
    bool                      dirty;
} Application;

static inline bool scc(bool code) {
    //scc means sdl check code, remember only use in sdl functions, avoid redundancy;
    if (!code) {
        fprintf(stderr, "Error: %s\n", SDL_GetError());
        return false;
    }
    return true;
}

static inline void *scp(void *ptr) {
    //scp means sdl check ptr, remember only use in sdl functions;
    if (!ptr) {
        fprintf(stderr, "Error: %s\n", SDL_GetError());
        return nullptr;
    }
    return ptr;
}

[[nodiscard]] SDL_Window *rt_create_sdl_window();

bool rt_allocate_buffer(Application *app);

float rt_intersect_sphere(const Sphere *sphere, Vec3f origin, Vec3f dir);

bool rt_init_scene(Application *app);

void rt_compute_lighting(const Application *app, Vec3f P, Vec3f N, float shininess, float *out_diffuse, float *out_specular);

Uint32 rt_trace_ray(const Application *app, Ray ray, int depth);

Uint32 rt_render_pixel(const Application *app, int x, int y);

void rt_draw_in_canvas(Application *app);

#endif // CORE_H
