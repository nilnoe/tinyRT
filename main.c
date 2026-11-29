//std=c23
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "la.h"

typedef struct {
    Vec3f o, v; // origin and direction(v) of the ray;
    float    t;
} Ray;

typedef struct {
    Vec3f origin, look_at; // look_at = (0, 0, 1);
} Camera;

typedef struct {
    Uint32 color;
    Vec3f      s; // location of Sphere;
    float radius;
    int specular;
    float reflectivity;
} Sphere;

typedef enum {
    LIGHT_AMBIENT,
    LIGHT_POINT,
    LIGHT_DIRECTIONAL,
} LightType;

typedef struct {
    LightType      type;
    float     intensity;
    union {
        Vec3f  position; // LIGHT_POINT;
        Vec3f direction; // LIGHT_DIRECTIONAL;
    };
} Light;

typedef struct {
    SDL_Window              *window;
    SDL_Renderer          *renderer;
    SDL_Texture            *texture;
    Uint32                  *buffer;
    Camera                   camera;
    Sphere                 *spheres;
    int               spheres_count;
    Light                   *lights;
    int                 light_count;
    int window_width, window_height;
    bool                      dirty;
} Application;

bool scc(bool code) {
    //scc means sdl check code, remember only use in sdl functions, avoid redundancy;
    if (!code) {
        fprintf(stderr, "Error: %s\n", SDL_GetError());
        return false;
    }
    return true;
}

void *scp(void *ptr) {
    //scp means sdl check ptr, remember only use in sdl functions;
    if (!ptr) {
        fprintf(stderr, "Error: %s\n", SDL_GetError());
        return nullptr;
    }
    return ptr;
}

[[nodiscard]] SDL_Window *rt_create_sdl_window() {
    const char *title    = "ray_tracing";
    constexpr int width  = 800;
    constexpr int height = 600;
    constexpr SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    SDL_Window *window   = scp(SDL_CreateWindow(title, width, height, flags));
    return window;
}

bool rt_allocate_buffer(Application *app) {
    if (!scc(SDL_GetWindowSizeInPixels(app->window, &app->window_width, &app->window_height))) {
        printf("Fail to get window size in pixel!\n");
        return false;
    }
    Uint32 *buffer = calloc(app->window_width * app->window_height, sizeof(Uint32));
    if (!buffer) return false;
    app->buffer = buffer;
    return true;
}

float rt_intersect_sphere(const Sphere *sphere, Vec3f origin, Vec3f dir) {
    Vec3f oc    = la_vec3f_sub(origin, sphere->s);
    float a     = la_vec3f_dot(dir, dir);
    float b     = 2.0f * la_vec3f_dot(oc, dir);
    float c     = la_vec3f_dot(oc, oc) - sphere->radius * sphere->radius;
    float delta = b * b - 4.0f * a * c;
    if (delta < 0.0f) return -1.0f;
    float sq = sqrtf(delta);
    float t1 = (-b - sq) / (2.0f * a);
    float t2 = (-b + sq) / (2.0f * a);
    // if (t2 < 1.0f) return -1.0f;
    // return (t1 >= 1.0f) ? t1 : t2;
    if (t2 < 0.001f) return -1.0f; // prevent self-intersection of shadow rays;
    return (t1 >= 0.001f) ? t1 : t2;
}

bool rt_init_scene(Application *app) {
    app->spheres_count = 4;
    Sphere *spheres = calloc(app->spheres_count, sizeof(*spheres));
    if (!spheres) return false;
    app->spheres = spheres;
    app->spheres[0] = (Sphere) {
        .color  = 0xFF00FF00,
        .radius = 1.8f,
        .s      = { .x = -3.6f, .y = 0.0f, .z = 4.5f },
        .specular = 50,
    };
    app->spheres[1] = (Sphere) {
        .color  = 0xFF00FF00,
        .radius = 1.8f,
        .s      = { .x =  3.8f, .y =  0.5f, .z = 4.5f },
        .specular = 70,
        .reflectivity = 0.2f,
    };
    app->spheres[2] = (Sphere) {
        .color  = 0xFF0000FF,
        .radius = 1.5f,
        .s      = { .x =  0.0f, .y = -1.2f, .z = 2.5f },
        .specular = 56,
        .reflectivity = 0.2f,
    };
    app->spheres[3] = (Sphere) {
        .color  = 0xFF00FFFF,
        .radius = 1000.0f,
        .s      = { .x = 0.0f, .y = -1001.0f, .z = 0.0f },
        .specular = 10,
        .reflectivity = 0.3f,
    };
    app->camera = (Camera) {
        .origin  = { .x = 0.0f, .y = 0.0f, .z = 0.0f },
        .look_at = { .x = 0.0f, .y = 0.0f, .z = 1.0f },
    };
    return true;
}

bool rt_init_lights(Application *app) {
    app->light_count = 3;
    Light *lights = calloc(app->light_count, sizeof(*lights));
    if (lights) { app->lights = lights; } else { return false;}
    app->lights[0] = (Light) { .type = LIGHT_AMBIENT,     .intensity = 0.2f };
    app->lights[1] = (Light) { .type = LIGHT_POINT,       .intensity = 0.6f, .position  = { .x = 2.0f, .y = 1.0f, .z = 1.0f} };
    app->lights[2] = (Light) { .type = LIGHT_DIRECTIONAL, .intensity = 0.2f, .direction = { .x = 1.0f, .y = 4.0f, .z = 4.0f} };
    return true;
}

void rt_compute_lighting
(const Application *app, Vec3f P, Vec3f N, float shininess, float *out_diffuse, float *out_specular) {
    *out_diffuse = 0.0f; *out_specular = 0.0f;
    Vec3f shadow_origin = la_vec3f_add(P, la_vec3f_scale(N, 0.001f));
    for (int k = 0; k < app->light_count; ++k) {
        Light *l = &app->lights[k]; // why use pointer? avoid copy struct;
        if (l->type == LIGHT_AMBIENT) {
            *out_diffuse += l->intensity;
            continue;
        }

        Vec3f L;
        float light_distance = FLT_MAX;
        if (l->type == LIGHT_POINT) {
            L = la_vec3f_sub(l->position, P);
            light_distance = la_vec3f_length(L);
            L = la_vec3f_normalize(L);
        } else {
            L = l->direction;
            L = la_vec3f_normalize(L);
        }
        float NdotL = la_vec3f_dot(N, L);
        if (NdotL <= 0.0f) continue;

        bool is_shadowed = false;
        for (int j = 0; j < app->spheres_count; ++j) {
            float t = rt_intersect_sphere(&app->spheres[j], shadow_origin, L);
            if (t > 0.0f && t < light_distance) {
                is_shadowed = true;
                break;
            }
        }
        if (is_shadowed) continue;
        *out_diffuse += l->intensity * NdotL;

        // below means 2 Mul (N dot L) Sub L;
        Vec3f R = la_vec3f_sub(la_vec3f_scale(N, 2 * NdotL), L);
        R = la_vec3f_normalize(R);
        Vec3f V = la_vec3f_sub(app->camera.origin, P);
        V = la_vec3f_normalize(V);
        float RdotV = la_vec3f_dot(R, V);
        if (RdotV > 0.0f) *out_specular += l->intensity * powf(RdotV, shininess);
    }
}

Uint32 rt_trace_ray(const Application *app, Ray ray, int depth) {
    if (depth <= 0) return 0xFF000000; // 递归太深了，返回黑色，防止栈溢出
    ray.t = FLT_MAX; int target = INT_MAX;
    for (int j = 0; j < app->spheres_count; ++j) {
        float t = rt_intersect_sphere(&app->spheres[j], ray.o, ray.v);
        if (t > 0.0f && t < ray.t) { ray.t = t; target = j; }
    }
    if (target == INT_MAX) return 0xFF584D39;
    Vec3f P = la_vec3f_add(ray.o, la_vec3f_scale(ray.v, ray.t));
    Vec3f N = la_vec3f_normalize(la_vec3f_sub(P, app->spheres[target].s));
    float diffuse, specular;
    rt_compute_lighting(app, P, N, app->spheres[target].specular, &diffuse, &specular);
    Uint32 base_color = app->spheres[target].color;
    Uint8 r_base = (base_color & 0xFF);
    Uint8 g_base = ((base_color >> 8) & 0xFF);
    Uint8 b_base = ((base_color >> 16) & 0xFF);
    specular = fminf(specular, 1.0f);
    float r_loc = fminf(r_base * diffuse + 255.0f * specular, 255.0f);
    float g_loc = fminf(g_base * diffuse + 255.0f * specular, 255.0f);
    float b_loc = fminf(b_base * diffuse + 255.0f * specular, 255.0f);
    float r_ref = 0, g_ref = 0, b_ref = 0;
    float reflectivity = app->spheres[target].reflectivity;
    if (reflectivity > 0.0f) {
        Vec3f D = la_vec3f_normalize(ray.v);
        float DdotN = la_vec3f_dot(D, N);
        Vec3f R = la_vec3f_sub(D, la_vec3f_scale(N, 2.0f * DdotN));
        Ray refl_ray = {
            .o = la_vec3f_add(P, la_vec3f_scale(N, 0.001f)),
            .v = R
        };
        Uint32 refl_color = rt_trace_ray(app, refl_ray, depth - 1);
        r_ref = (refl_color & 0xFF);
        g_ref = ((refl_color >> 8) & 0xFF);
        b_ref = ((refl_color >> 16) & 0xFF);
    }
    // 3. 混合本地颜色和反射颜色
    // 如果 reflectivity 是 0.5，就一半取物体本身颜色，一半取镜面反射颜色
    float r_final = r_loc * (1.0f - reflectivity) + r_ref * reflectivity;
    float g_final = g_loc * (1.0f - reflectivity) + g_ref * reflectivity;
    float b_final = b_loc * (1.0f - reflectivity) + b_ref * reflectivity;

    return 0xFF000000 | ((Uint8)b_final << 16) | ((Uint8)g_final << 8) | (Uint8)r_final;
}

Uint32 rt_render_pixel(const Application *app, int x, int y) {
    float aspect = (float)app->window_width / app->window_height;
    float u      = ((x + 0.5f)              / app->window_width  * 2.0f - 1.0f) * aspect;
    float v      = 1.0f - (y + 0.5f)        / app->window_height * 2.0f;
    Ray primary_ray = { .o = app->camera.origin, .v = { .x = u, .y = v, .z = 1.0f } };
    return rt_trace_ray(app, primary_ray, 5);
}

void rt_draw_in_canvas(Application *app) {
    for (int h = 0; h < app->window_height; ++h) {
        for (int w = 0; w < app->window_width; ++w) {
            app->buffer[w + h * app->window_width] = rt_render_pixel(app, w, h);
        }
    }
}

SDL_AppResult SDL_AppInit
(void **appstate, [[maybe_unused]] int argc, [[maybe_unused]] char *argv[]) {
    Application *app    = calloc(1, sizeof(*app));
    *appstate           = app;
    if (! app)                                              return SDL_APP_FAILURE;
    if (! scc(      SDL_Init(SDL_INIT_VIDEO))) return SDL_APP_FAILURE;
    if (!(app->window   = rt_create_sdl_window()))          return SDL_APP_FAILURE;
    if (!(app->renderer = scp(SDL_CreateRenderer(app->window, nullptr)))) return SDL_APP_FAILURE;
    if (! scc(      SDL_SetRenderVSync(app->renderer, 1))) { printf("vsync is not enabled\n"); }
    if (! rt_allocate_buffer(app))                          return SDL_APP_FAILURE;
    if (! rt_init_scene(app))                               return SDL_APP_FAILURE;
    if (!(rt_init_lights(app)))                             return SDL_APP_FAILURE;
    if (!(app->texture  = scp(SDL_CreateTexture(app->renderer,
                        SDL_PIXELFORMAT_ABGR8888,
                        SDL_TEXTUREACCESS_STREAMING,
                        app->window_width, app->window_height)))) {
          return SDL_APP_FAILURE;
    }
    //remember to turn off below in right time;
    scc(SDL_SetTextureBlendMode(app->texture, SDL_BLENDMODE_NONE));
    scc(SDL_SetRenderDrawColor(app->renderer, 112, 128, 146, 255));
    app->dirty = true;
    printf("Ok\n");
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
    Application *app = appstate;
    if (app->dirty) {
        scc(SDL_RenderClear(app->renderer));
        rt_draw_in_canvas(app);
        scc(SDL_UpdateTexture(app->texture, nullptr,
                app->buffer, app->window_width * sizeof(Uint32)));
        scc(SDL_RenderTexture(app->renderer, app->texture, nullptr, nullptr));
        scc(SDL_RenderPresent(app->renderer));
        app->dirty = false;
    }
    SDL_Delay(16);
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
    (void)appstate;
    if (event->type == SDL_EVENT_QUIT) return SDL_APP_SUCCESS;
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, [[maybe_unused]] SDL_AppResult result) {
    Application *app = appstate;
    if (!app)          return;
    if (app->buffer)   free(app->buffer);
    if (app->lights)   free(app->lights);
    if (app->texture)  SDL_DestroyTexture(app->texture);
    if (app->renderer) SDL_DestroyRenderer(app->renderer);
    if (app->window)   SDL_DestroyWindow(app->window);
    free(app);
}
