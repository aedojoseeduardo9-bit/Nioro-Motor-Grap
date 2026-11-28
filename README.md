# Nioro Motor Grap

Motor gráfico **100% nativo** para crear juegos y apps: núcleo en **C++**, scripts en
**JavaScript** (intérprete QuickJS integrado, sin navegador ni WebView), render en la **GPU**
con OpenGL ES 3.0 y exportación directa a **APK de Android**.

![Galería de materiales](docs/materiales.png)

| Hola Cubo | Juego "Esquiva" |
|---|---|
| ![Hola Cubo](docs/hola-cubo.png) | ![Esquiva](docs/esquiva.png) |

| Aventura 3D (estilo Star Nova) |
|---|
| ![Aventura 3D](docs/aventura-3d.png) |

![Mascota y Pelota de Colores](docs/mascota-y-pelota.png)

*Mascota (estilo Pocket Pip) y Pelota de Colores (estilo Color Flow): todo creado desde cero con el motor.*

*Capturas generadas automáticamente por el propio motor (`--screenshot`).*

## Qué incluye (v0.1)

- **Render PBR** en GPU: luz física (Cook-Torrance / GGX), cielo con sol, niebla, tonemapping ACES.
- **64.000 materiales** procedurales (20 familias × 8 tintes × 5 tonos × 5 acabados × 4 escalas × 4 edades),
  calculados en la GPU: no ocupan espacio en disco. Ver [docs/materiales.md](docs/materiales.md).
- **JavaScript nativo**: escribes `main.js` y el motor C++ lo ejecuta. Ver [docs/api-javascript.md](docs/api-javascript.md).
- **Formas**: cubo, esfera, plano, cilindro, cono, toro, aro y formas planas 2D (cuadro, disco, arco).
- **2D y 3D**: cámara 2D, sprites, colores puros, fondo liso.
- **Imágenes**: lector de PNG propio y **pixel art dibujado con código** (`images.draw`).
- **Sonido propio**: sintetizador de efectos (18 listos), música con notas y lector de WAV.
- **Partículas**: explosiones, estelas, burbujas, corazones, estrellas.
- **Física**: gravedad, rebotes, choques, suelo, triggers y rayos.
- **Interfaz**: fuente propia con tildes y ñ, botones, imágenes, joystick táctil, multitáctil.
- **Guardar datos**: récords y progreso con `storage`.
- **Biblioteca de 115.616 elementos**: objetos, animaciones, texturas, físicas, efectos y widgets de interfaz
  con el estilo de Nioro Box ([docs/biblioteca.md](docs/biblioteca.md)).
- **Interfaz suave**: tarjetas con esquinas redondeadas, anillos, líneas, halos y una fuente fina para
  números grandes, sin dientes a cualquier tamaño (ejemplo: [`examples/panel`](examples/panel/main.js)).
- **Compilar APK dentro de la app**, sin Android Studio (compilador y firmador de APK propios).
- **Asistente Nioro IA** (Claude Opus 5.5) en un globo flotante animado.
- **Animaciones** en toda la app y biblioteca `anim` (curvas, resortes, transiciones) para tus juegos.

Todo esto está **escrito desde cero** dentro del motor: no usa programas ni librerías externas para
imágenes, sonido, física, partículas ni texto.
- **Entrada**: teclado, ratón y pantalla táctil con la misma API.
- **Android**: `NativeActivity` + EGL + GLES3. Sin código Java. Ver [docs/android.md](docs/android.md).
- **Herramienta `nioro`**: compilar, ejecutar, crear juegos y **compilar APK con un comando**.
- **Integración continua**: GitHub Actions compila, prueba, renderiza los ejemplos y genera el APK.

## Descargar e instalar

**Nioro Motor Grap** (el motor con su editor) para **Windows, Mac, Android y Linux**:
[Releases → nioro-ultima](https://github.com/aedojoseeduardo9-bit/Nioro-Motor-Grap/releases/tag/nioro-ultima).
Instrucciones en [docs/instalar.md](docs/instalar.md) y cómo se usa en [docs/usar-la-app.md](docs/usar-la-app.md).

![Nioro Motor Grap con el asistente Nioro IA](docs/editor.png)

![Biblioteca](docs/biblioteca.png)

## Empezar en 1 minuto (Linux)

```bash
sudo apt install cmake ninja-build g++ libglfw3-dev libasound2-dev
```

```bash
python3 tools/nioro.py run examples/hola-cubo
```

Otros ejemplos:

| Ejemplo | Qué muestra |
|---|---|
| `examples/biblioteca` | galería de la biblioteca: objetos, animaciones, texturas, físicas, efectos |
| `examples/menu` | la app "Nioro Juegos": menú que abre todos los juegos |
| `examples/pelota-colores` | 2D estilo Color Flow: toca para saltar, sonido, música, partículas, récord |
| `examples/mascota` | mascota virtual estilo Pocket Pip: pixel art en código, botones, guardado en tiempo real |
| `examples/aventura-3d` | 3D estilo Star Nova: islas flotantes, física, joystick, estrellas |
| `examples/juego-esquiva` | 3D arcade sencillo |
| `examples/materiales` | galería de materiales (ESPACIO cambia) |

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

## Crear instalables

```bash
python3 tools/nioro.py export games/mi-juego
```

Crea el instalable del sistema donde lo ejecutas: Windows `.zip`, Mac `.dmg` o Linux `.tar.gz`.
Para los tres a la vez, más Android, usa GitHub Actions (ver [docs/instalar.md](docs/instalar.md)).

## Compilar APK

```bash
python3 tools/nioro.py apk games/mi-juego --name "Mi Juego"
```

El APK queda en `dist/`. Necesitas el Android SDK + NDK (Android Studio los instala).
**Sin instalar nada**: en GitHub → *Actions* → *Nioro Build* → *Run workflow*, escribe la carpeta
de tu juego y descarga el APK en *Artifacts*.

## Estructura

```
app/               la aplicación Nioro Motor Grap (editor, hecho con el propio motor)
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

- [Instalar en Windows, Mac y Android](docs/instalar.md)
- [Usar la app (editor)](docs/usar-la-app.md)
- [Arquitectura](docs/arquitectura.md)
- [API de JavaScript](docs/api-javascript.md)
- [Biblioteca de materiales](docs/materiales.md)
- [Android y APK](docs/android.md)
- [Mis juegos y el motor](docs/mis-juegos.md)
- [Biblioteca (115.616 elementos)](docs/biblioteca.md)
- [Pedidos para la biblioteca](docs/pedidos.md)
- [Hoja de ruta](docs/roadmap.md)
