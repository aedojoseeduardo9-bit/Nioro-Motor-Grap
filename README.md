# Nioro Motor Grap

Motor gráfico **100% nativo** para crear juegos y apps: núcleo en **C++**, scripts en
**JavaScript** (intérprete QuickJS integrado, sin navegador ni WebView), render en la **GPU**
con OpenGL ES 3.0 y exportación directa a **APK de Android**.

![Galería de materiales](docs/materiales.png)

| Hola Cubo | Juego "Esquiva" |
|---|---|
| ![Hola Cubo](docs/hola-cubo.png) | ![Esquiva](docs/esquiva.png) |

![Pelota de Colores](docs/pelota-colores.png)

*Pelota de Colores: juego 2D de ejemplo (toca para saltar y cruza el color de tu pelota).*

*Capturas generadas automáticamente por el propio motor (`--screenshot`).*

## Qué incluye (v0.1)

- **Render PBR** en GPU: luz física (Cook-Torrance / GGX), cielo con sol, niebla, tonemapping ACES.
- **64.000 materiales** procedurales (20 familias × 8 tintes × 5 tonos × 5 acabados × 4 escalas × 4 edades),
  calculados en la GPU: no ocupan espacio en disco. Ver [docs/materiales.md](docs/materiales.md).
- **JavaScript nativo**: escribes `main.js` y el motor C++ lo ejecuta. Ver [docs/api-javascript.md](docs/api-javascript.md).
- **Formas**: cubo, esfera, plano, cilindro, cono, toro, aro y formas planas 2D (cuadro, disco, arco).
- **2D y 3D**: cámara 2D, colores puros, fondo liso; interfaz con texto, rectángulos y botones.
- **Guardar datos**: récords y progreso con `storage`.
- **Entrada**: teclado, ratón y pantalla táctil con la misma API.
- **Android**: `NativeActivity` + EGL + GLES3. Sin código Java. Ver [docs/android.md](docs/android.md).
- **Herramienta `nioro`**: compilar, ejecutar, crear juegos y **compilar APK con un comando**.
- **Integración continua**: GitHub Actions compila, prueba, renderiza los ejemplos y genera el APK.

## Empezar en 1 minuto (Linux)

```bash
sudo apt install cmake ninja-build g++ libgles-dev libegl-dev libglfw3-dev
```

```bash
python3 tools/nioro.py run examples/hola-cubo
```

Otros ejemplos: `examples/materiales` (galería, ESPACIO cambia materiales),
`examples/juego-esquiva` (3D; flechas o toques) y `examples/pelota-colores` (2D; toca para saltar).

## Tu primer juego

```bash
python3 tools/nioro.py new mi-juego
```

```bash
python3 tools/nioro.py run games/mi-juego
```

```js
// games/mi-juego/main.js
const cubo = scene.create("cube", { position: [0, 1, 0], material: "Metal/Oro/Pulido" });
nioro.onUpdate((dt) => { cubo.rotation.y += dt; });
```

## Compilar APK

```bash
python3 tools/nioro.py apk games/mi-juego --name "Mi Juego"
```

El APK queda en `dist/`. Necesitas el Android SDK + NDK (Android Studio los instala).
**Sin instalar nada**: en GitHub → *Actions* → *Nioro Build* → *Run workflow*, escribe la carpeta
de tu juego y descarga el APK en *Artifacts*.

## Estructura

```
engine/            motor en C++ (núcleo, render, materiales, escena, JavaScript)
runtime/desktop/   reproductor de PC (nioro-player)
runtime/android/   proyecto Android (Gradle + CMake + NativeActivity)
tools/             nioro.py (CLI) y nioro-materials
examples/          juegos de ejemplo
games/             tus juegos
docs/              documentación
tests/             pruebas
```

## Documentación

- [Arquitectura](docs/arquitectura.md)
- [API de JavaScript](docs/api-javascript.md)
- [Biblioteca de materiales](docs/materiales.md)
- [Android y APK](docs/android.md)
- [Mis juegos y el motor](docs/mis-juegos.md)
- [Pedidos para la biblioteca](docs/pedidos.md)
- [Hoja de ruta](docs/roadmap.md)
