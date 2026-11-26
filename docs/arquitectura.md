# Arquitectura

```
          main.js (tu juego)
               │  API: scene, materials, input, nioro
     ┌─────────▼──────────┐
     │  ScriptEngine      │  QuickJS embebido (C), sin navegador
     └─────────┬──────────┘
     ┌─────────▼──────────┐
     │  Engine (C++)      │  bucle: update(dt) → render()
     ├────────────────────┤
     │ Scene     entidades, cámara, luz, ambiente
     │ Material  biblioteca de 64.000 materiales procedurales
     │ Renderer  PBR en OpenGL ES 3.0 (shaders GLSL ES 3.00)
     │ Input     teclado / ratón / táctil
     │ fs        lectura de archivos (disco o assets del APK)
     └─────────┬──────────┘
        ┌──────┴───────┐
  runtime/desktop   runtime/android
  GLFW + EGL        NativeActivity + EGL
```

## Decisiones

- **Una sola API gráfica (GLES 3.0) en todas partes**: en PC se usa a través de EGL
  (Mesa, NVIDIA, AMD, Intel lo soportan), así el juego se ve igual en el PC y en el móvil.
  El renderizador está aislado en `engine/src/render/` para añadir un backend **Vulkan**.
- **Materiales procedurales**: en vez de 50.000 texturas (gigas de datos) se usan
  parámetros + patrones calculados en la GPU.
- **JavaScript con QuickJS**: ligero (~1 MB), rápido de arrancar, compila en Android con el
  NDK y no depende de WebView.
- **Sin dependencias pesadas**: QuickJS y GLFW se descargan solos con CMake.

## Compilar a mano

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build && ctest --test-dir build
```

```bash
./build/runtime/desktop/nioro-player examples/hola-cubo
```

Para compilar sin internet: `-DNIORO_QUICKJS_DIR=/ruta/a/quickjs`.
