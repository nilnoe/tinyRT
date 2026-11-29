# tinyRT
This is a personal experimental project: a tiny ray tracer written in pure C23.
The final result is shown in the image below.

![Rendering](./image.png)

# QUICK START
If you are using macOS, please first ensure that you have Homebrew installed.
If you do not have SDL3 installed, first:

```console
$ brew install sdl3
```
Then:

```console
$ cc nob.c -o nob && ./nob
```

# FEATURES

- **Whitted-style Ray Tracing**: Implements recursive ray tracing with configurable depth for specular reflections.
- **Shadows & Lighting**: Supports hard shadows via shadow rays, along with ambient, point, and directional lights using the Phong reflection model.
- **Data-Driven Architecture**: The scene (camera, spheres, lights) is fully decoupled from the rendering engine, defined statically in a single header (`scene.h`) at compile time.
- **Pure C23 & SDL3**: Written from scratch using modern C23 features (e.g., `nullptr`, designated initializers, `[[nodiscard]]`) and SDL3 for cross-platform windowing.
