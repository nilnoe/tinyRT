#ifndef SCENE_H
#define SCENE_H

#include <stdint.h>
#include "la.h"

typedef struct {
    Vec3f origin, look_at;
} Camera;

typedef struct {
    uint32_t color;
    Vec3f      s; // center of sphere;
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
        Vec3f  position;  // LIGHT_POINT
        Vec3f direction;  // LIGHT_DIRECTIONAL
    };
} Light;

typedef struct {
    Camera camera;
    const Sphere *spheres;
    int spheres_count;
    const Light *lights;
    int light_count;
} Scene;

static const Sphere my_spheres[] = {
    {
        .color = 0xFF00FF00,
        .radius = 1.8f,
        .s = { .x = -3.6f, .y = 0.0f, .z = 4.5f },
        .specular = 50,
        .reflectivity = 0.0f
    },
    {
        .color = 0xFF00FF00,
        .radius = 1.8f,
        .s = { .x = 3.8f, .y = 0.5f, .z = 4.5f },
        .specular = 70,
        .reflectivity = 0.2f
    },
    {
        .color = 0xFF0000FF,
        .radius = 1.5f,
        .s = { .x = 0.0f, .y = -1.2f, .z = 2.5f },
        .specular = 56,
        .reflectivity = 0.2f
    },
    {
        .color = 0xFF00FFFF,
        .radius = 1000.0f,
        .s = { .x = 0.0f, .y = -1001.0f, .z = 0.0f },
        .specular = 10,
        .reflectivity = 0.3f
    }
};

static const Light my_lights[] = {
    {
        .type = LIGHT_AMBIENT,
        .intensity = 0.2f
    },
    {
        .type = LIGHT_POINT,
        .intensity = 0.6f,
        .position = { .x = 2.0f, .y = 1.0f, .z = 1.0f }
    },
    {
        .type = LIGHT_DIRECTIONAL,
        .intensity = 0.2f,
        .direction = { .x = 1.0f, .y = 4.0f, .z = 4.0f }
    }
};

static inline const Scene* rt_get_scene(void) {
    static const Scene my_scene = {
        .camera = {
            .origin  = { .x = 0.0f, .y = 0.0f, .z = 0.0f },
            .look_at = { .x = 0.0f, .y = 0.0f, .z = 1.0f }
        },
        .spheres = my_spheres,
        .spheres_count = sizeof(my_spheres) / sizeof(Sphere),
        .lights = my_lights,
        .light_count = sizeof(my_lights) / sizeof(Light)
    };
    return &my_scene;
}

#endif // SCENE_H
