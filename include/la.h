//la.h
#ifndef LA_H
#define LA_H

#include <math.h>

typedef struct { union { struct { float x, y, z; }; struct { float r, g, b; }; }; } Vec3f;

static inline Vec3f la_vec3f_add(Vec3f a, Vec3f b) {
    return (Vec3f) { .x = a.x + b.x, .y = a.y + b.y, .z = a.z + b.z };
}
static inline Vec3f la_vec3f_sub(Vec3f a, Vec3f b) {
    return (Vec3f){ .x = a.x - b.x, .y = a.y - b.y, .z = a.z - b.z };
}
static inline Vec3f la_vec3f_mul(Vec3f v1, Vec3f v2) {
    return (Vec3f){ .x = v1.x * v2.x, .y = v1.y * v2.y, .z = v1.z * v2.z };
}
static inline Vec3f la_vec3f_div(Vec3f v1, Vec3f v2) {
    return (Vec3f){ .x = v1.x / v2.x, .y = v1.y / v2.y, .z = v1.z / v2.z };
}
static inline Vec3f la_vec3f_scale(Vec3f v, float s) {
    return (Vec3f){ .x = v.x * s, .y = v.y * s, .z = v.z * s };
}
static inline float la_vec3f_dot(Vec3f a, Vec3f b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
static inline float la_vec3f_length(Vec3f v) {
    return sqrtf(la_vec3f_dot(v, v));
}
static inline Vec3f la_vec3f_normalize(Vec3f v) {
    float len = la_vec3f_length(v);
    if (len == 0.0f) return v;
    float inv = 1.0f / len;
    return la_vec3f_scale(v, inv);
}
#endif // LA_H
