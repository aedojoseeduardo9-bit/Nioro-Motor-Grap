# API de JavaScript

Cada juego es una carpeta con un `main.js`. El motor lo ejecuta con QuickJS,
integrado dentro del motor C++ (no hay navegador, ni HTML, ni WebView).
Se admite JavaScript moderno (ES2023): `class`, `const`, funciones flecha, `...`, etc.

## Ciclo de vida

```js
nioro.onStart(() => { /* una vez, antes del primer frame */ });
nioro.onUpdate((dt) => { /* cada frame; dt = segundos desde el anterior */ });
```

| Propiedad / función | Descripción |
|---|---|
| `nioro.time` | segundos desde que empezó el juego |
| `nioro.width`, `nioro.height` | tamaño de la pantalla en píxeles |
| `nioro.version` | versión del motor |
| `nioro.log(...)` / `console.log(...)` | escribir en la consola (logcat en Android) |
| `nioro.quit()` | cerrar el juego |

## Escena

```js
const e = scene.create("sphere", {
  position: [0, 1, 0],      // opcional
  rotation: [0, 0, 0],      // radianes, opcional
  scale: 2,                 // número o [x, y, z], opcional
  color: [1, 0.5, 0.5],     // multiplica el color del material, opcional
  material: "Madera/Nogal", // nombre, búsqueda o id, opcional
});
```

Formas 3D: `cube`, `sphere`, `plane`, `cylinder`, `cone`, `torus`, `ring`
(también en español: `cubo`, `esfera`, `plano`, `cilindro`, `cono`, `toro`, `aro`).

Formas planas 2D (en el plano XY): `quad`/`cuadro`, `disc`/`disco` y `arc`/`arco`
(sector de anillo; `angle` en grados, por defecto 90):

```js
scene.create("arc", { angle: 120, scale: 4, material: "Neón/Rojo", unlit: true });
```

Opción `unlit: true`: colores puros sin luz ni sombras (ideal para 2D).

| | |
|---|---|
| `scene.count` | número de entidades vivas |
| `scene.clear()` | borra todo |
| `scene.camera.set([x,y,z], [objetivoX,Y,Z], fov)` | cámara 3D |
| `scene.camera.set2D(x, y, alto)` | cámara 2D mirando al plano XY; `alto` = unidades visibles en vertical |
| `scene.environment.background([r,g,b])` | fondo de un solo color (sin argumentos vuelve al cielo) |
| `scene.light.set([dirX,dirY,dirZ], [r,g,b], intensidad)` | luz principal (sol) |
| `scene.environment.sky(arriba, horizonte, suelo)` | colores del cielo `[r,g,b]` |
| `scene.environment.fog(densidad)` | niebla (0 = sin niebla, 0.03 = suave) |
| `scene.environment.ambient(v)` | luz ambiente (por defecto 0.7) |
| `scene.environment.exposure(v)` | exposición (por defecto 1) |

## Entidades

```js
e.position.x += 1;            // también e.position.y / .z
e.rotation.y = Math.PI / 2;
e.scale.set(1, 2, 1);
e.setPosition(0, 1, 0).setScale(2).setMaterial("Mármol/Carrara/Pulido");
e.setColor(1, 0, 0);          // tinte
e.material = 12345;           // por id
e.visible = false;
e.unlit = true;               // colores puros (2D)
e.distanceTo(otra);           // distancia entre centros
e.destroy();
```

## Materiales

```js
materials.count                 // 64000
materials.find("oro pulido")    // -> id (o null)
materials.name(id)              // -> "Metal/Oro/Medio/Pulido/Normal/Nuevo"
materials.search("madera nogal", 20)  // -> [ids...]
materials.random()              // -> id al azar
```

## Entrada

```js
input.key("ArrowLeft")        // true mientras está pulsada
input.keyPressed("Space")     // true solo en el frame en que se pulsa
input.pointer                 // { x, y, down } - ratón o dedo
input.tapped                  // true solo en el frame del toque / clic
input.touches                 // todos los dedos: [{id, x, y}] (multitáctil)
input.newTouches              // dedos que tocaron en este frame
input.drag                    // {x, y}: cuánto se movió el dedo desde el frame anterior
```

Teclas: `"A"`–`"Z"`, `"0"`–`"9"`, `"Space"`, `"Enter"`, `"Escape"`, `"ArrowLeft"`,
`"ArrowRight"`, `"ArrowUp"`, `"ArrowDown"`, `"Shift"`, `"Ctrl"`, `"Tab"`, `"Backspace"`.

## Interfaz (texto, rectángulos, botones)

Se dibuja encima de la escena, cada frame, en píxeles (origen arriba a la izquierda):

```js
nioro.onUpdate(() => {
  const s = Math.min(nioro.width / 540, nioro.height / 960);   // escala para cualquier pantalla
  ui.rect(0, 0, nioro.width, 80 * s, [0, 0, 0, 0.5]);
  ui.text("Puntos: " + puntos, 20 * s, 25 * s, { size: 32 * s, color: [1, 1, 0] });
  if (ui.button("Pausa", nioro.width - 180 * s, 15 * s, 160 * s, 50 * s)) pausar();
});
```

| | |
|---|---|
| `ui.text(texto, x, y, {size, color, align})` | `align`: `"left"`, `"center"`, `"right"` |
| `ui.rect(x, y, ancho, alto, [r,g,b,a])` | rectángulo |
| `ui.button(texto, x, y, ancho, alto, {background, color, size})` | dibuja un botón; devuelve `true` al tocarlo |
| `ui.textWidth(texto, size)` | ancho del texto en píxeles |

Más funciones de interfaz:

| | |
|---|---|
| `ui.text(t, x, y, {shadow: true})` | texto con sombra |
| `ui.circle(x, y, radio, [r,g,b,a])` | círculo |
| `ui.image("pip.png", x, y, ancho, alto, {color, frame: [col, fila, cols, filas]})` | imagen (o un cuadro de una hoja de sprites) |
| `ui.joystick("nombre", x, y, radio)` | joystick táctil; devuelve `{x, y, active}` con `y` hacia arriba |

La fuente es **propia** (dibujada a mano en `engine/src/render/FontData.inc`, 5×9 píxeles) y tiene
tildes, `ñ`, `ü`, `¿`, `¡` y símbolos como `♥ ★ • ← → ↑ ↓`. Se puede editar cambiando `#` y `.`.

### Formas suaves y fuente fina

Se calculan por distancia en la GPU: los bordes salen lisos a cualquier tamaño.

| | |
|---|---|
| `ui.roundRect(x, y, ancho, alto, radio, color, {border, color2})` | tarjeta con esquinas redondeadas; `border` = solo el borde (grosor); `color2` = degradado hacia abajo |
| `ui.ring(x, y, radio, grosor, color, {value, from})` | anillo o arco: `value` 0..1, `from` en grados (0 = arriba) |
| `ui.line(x1, y1, x2, y2, grosor, color)` | línea con puntas redondas |
| `ui.triangle(x1, y1, x2, y2, x3, y3, color, redondeo)` | triángulo relleno |
| `ui.glow(x, y, radio, color)` | halo de luz que se desvanece |
| `ui.text(t, x, y, {font: "fina", spacing})` | fuente lineal: `"fina"`, `"ligera"`, `"normal"`, `"media"`, `"negrita"` (o un número de grosor); `spacing` = separación extra |
| `ui.textWidth(t, size, {font, spacing})` | ancho con la fuente lineal (sin `font`, con la de píxeles) |

La fuente lineal es la misma fuente de píxeles unida con trazos (y números curvos hechos a mano):
es proporcional, pero los números miden todos lo mismo para que un reloj no se mueva.

```js
ui.roundRect(20, 20, 360, 180, 16, [1, 1, 1, 0.06]);
ui.ring(110, 110, 60, 9, [0.55, 0.36, 0.96], { value: 0.7 });
ui.text("20:31", 200, 60, { size: 64, font: "fina" });
```

## Guardar datos

```js
let record = storage.get("record", 0);   // valor por defecto si no existe
storage.set("record", 25);               // se guarda al instante en el dispositivo
storage.remove("record");
```

Se guarda cualquier dato que se pueda pasar a JSON (números, textos, listas, objetos).
En PC va a `~/.nioro/<juego>.json`; en Android, a la memoria interna de la app.

## Imágenes y sprites

Las imágenes PNG de la carpeta del juego se usan directamente (el lector de PNG es propio):

```js
const pip = scene.create("sprite", { image: "pip.png", scale: [2, 2, 1] });  // imagen plana 2D
pip.setImage("pip_feliz.png");
pip.setFrame(2, 0, 4, 1);      // cuadro 3 de una hoja de 4 cuadros en horizontal
pip.alpha = 0.5;               // semitransparente
scene.create("cube", { image: "caja.png" });   // imagen sobre un objeto 3D
```

También se pueden **dibujar imágenes con código**, sin ningún programa de dibujo:

```js
images.draw("corazon", [
  ".aa.aa.",
  "aaaaaaa",
  ".aaaaa.",
  "..aaa..",
  "...a...",
], { a: "#ff4060" });                     // cada letra es un color; "." = transparente

images.generate("cielo", 4, 64, (x, y) => [0.3, 0.5, 1 - y / 64, 1]);  // degradado por función

scene.create("sprite", { image: "corazon", scale: 1 });
ui.image("corazon", 20, 20, 48, 48);
```

## Sonido y música

Todo el audio lo genera el motor: no hace falta ningún archivo (aunque también lee `.wav`).

```js
audio.play("salto");                          // efecto listo
audio.play("moneda", { volume: 0.5, pitch: 1.2 });
audio.play("disparo.wav");                    // archivo WAV de la carpeta del juego
audio.play({ wave: "square", freq: 300, freqEnd: 900, sustain: 0.1, release: 0.2 });  // efecto a medida
audio.volume(0.8);                            // volumen general
```

Efectos listos (`audio.presets`): `salto`, `moneda`, `explosion`, `golpe`, `disparo`, `poder`, `click`,
`perder`, `ganar`, `burbuja`, `pop`, `beso`, `comer`, `dormir`, `cambio`, `punto`, `alerta`, `paso`.

Parámetros a medida: `wave` (`square`/`cuadrada`, `saw`/`sierra`, `sine`/`seno`, `noise`/`ruido`,
`triangle`/`triangulo`), `freq`, `freqEnd`, `attack`, `sustain`, `release`, `volume`, `duty`, `vibrato`,
`vibratoSpeed`, `arpeggio`, `lowpass`, `tremolo` y `preset` (para partir de un efecto listo).

**Música con notas** (se repite sola):

```js
audio.music({
  bpm: 120, steps: 2,                 // steps = pasos por pulso
  tracks: [
    { wave: "square", volume: 0.15, notes: "C5 E5 G5 C6:2 . G5 E5" },   // ":2" = dura 2 pasos, "." = silencio
    { wave: "triangle", volume: 0.3, notes: "C3:4 G2:4" },
  ],
}, { volume: 0.5 });
audio.stopMusic();
```

## Partículas

```js
particles.burst({                    // explosión de una vez
  position: [0, 1, 0], count: 40,
  color: [1, 0.8, 0.2], colorEnd: [1, 0.2, 0],
  size: 0.3, sizeEnd: 0, speed: 5, spread: 1, life: 0.8,
  gravity: [0, -9, 0], shape: "star",       // soft, circle, square, star, heart, ring
  additive: true,                           // brillo (false = normal, para humo)
  flat: false,                              // true = solo en el plano XY (2D)
});

const estela = particles.emitter({ follow: jugador, rate: 50, color: [0.3, 0.6, 1], size: 0.2, life: 0.4 });
estela.stop(); estela.start(); estela.remove();
```

## Física

```js
physics.gravity(0, -20, 0);
const suelo = scene.create("cube", { scale: [20, 1, 20], body: { static: true } });
const bola = scene.create("sphere", { position: [0, 5, 0], body: { mass: 1, bounce: 0.6 } });

bola.body.velocity.x = 3;            // velocidad
bola.body.impulse(0, 8, 0);          // empujón
if (bola.body.onGround) { /* está apoyada */ }

bola.onCollide((otro) => { if (otro === meta) ganar(); });
const moneda = scene.create("torus", { body: { static: true, trigger: true } });  // trigger: detecta, no choca
const rayo = physics.raycast([0, 10, 0], [0, -1, 0], 50);   // {entity, distance} o null
```

Opciones del cuerpo: `mass`, `static`, `bounce`, `friction`, `trigger`, `kinematic` (lo mueves tú y empuja a
los demás), `shape` (`"sphere"`/`"box"`, por defecto según la forma), `size`, `offset`, `gravityScale`, `lockZ`
(juegos 2D).

## Animaciones (`anim`)

```js
anim.ease.outBack(t)                       // curvas: linear, inQuad, outQuad, inOutQuad, outCubic,
                                           // inOutCubic, outBack, inBack, outElastic, outBounce
const x = anim.spring("boton", destino);   // sigue al destino con un resorte (rebota)
const y = anim.approach("panel", destino, 8);   // se acerca suave, sin rebote
anim.tween(obj, { x: 5, alpha: 0 }, 0.5, "outBack", () => console.log("listo"));
anim.pulse(1)                              // 0..1 que late 1 vez por segundo
anim.progress(inicio, 0.4, retraso)        // 0..1 desde un momento dado
```

## Biblioteca (`biblioteca`)

Más de **115.000 elementos** listos, todos generados por el motor (ver [biblioteca.md](biblioteca.md)):

```js
const arbol = biblioteca.crear("Árbol/Pino/Otoño/Grande", { position: [2, 0, 0] });   // objeto
biblioteca.animar(arbol, "Balancear/Lenta/Suave");          // animación (objetos o entidades)
cubo.setImage(biblioteca.textura("Ladrillos/Fuego"));        // textura generada
biblioteca.aplicarFisica(pelota, "Pelota de goma/Luna");     // física
biblioteca.efecto("Fuegos artificiales/Oro", [0, 3, 0]);     // efecto de partículas
biblioteca.dibujar("Reloj/Violeta/Original/Morado", 20, 20, 380, 190);  // widget de interfaz (en onUpdate)
biblioteca.objetos.lista("robot", 20)                         // buscar (ids)
biblioteca.objetos.nombre(id)                                 // nombre completo
biblioteca.buscar("fuego")                                    // en todas las categorías
```

Los nombres pueden ser parciales y sin tildes: `"arbol otono grande"` funciona. Los objetos
son grupos de piezas: `obj.setPosition()`, `obj.setRotation()`, `obj.setScale()`, `obj.position.x`,
`obj.addBody({...})`, `obj.onCollide(fn)`, `obj.destroy()`.

## Estilo Nioro Box (`estilo`)

Piezas para hacer interfaces con la estética del panel Nioro Box (también como `style`). Los
widgets completos se dibujan con `biblioteca.dibujar(...)` (ver [biblioteca.md](biblioteca.md#interfaz-estilo-nioro-box)).

| | |
|---|---|
| `estilo.usar({tema, aspecto, acento})` | por nombre o número: `"Negro"`, `"Plano"`, `"Cian"`... |
| `estilo.escala(n)` | tamaño de textos y márgenes (sin número: según la pantalla) |
| `estilo.fondo(tema, x, y, ancho, alto, radio)` | fondo del tema (sin rectángulo: toda la pantalla) |
| `estilo.tarjeta(x, y, ancho, alto, {aspecto, radio, color})` | tarjeta del aspecto actual |
| `estilo.titulo(texto, x, y, color, {size, derecha, ancho})` | título pequeño en mayúsculas; devuelve dónde empieza el contenido |
| `estilo.texto(texto, x, y, {size, font, color, align, ancho})` | texto; con `ancho` recorta con "…" |
| `estilo.numero(texto, x, y, size, {font, color, align})` | número grande y fino; devuelve su ancho |
| `estilo.anillo(x, y, radio, valor, color, {grosor, texto})` | anillo de progreso |
| `estilo.barra(x, y, ancho, alto, valor, color)` | barra de progreso |
| `estilo.grafica(x, y, ancho, alto, valores, color, {max, min})` | gráfica de línea con relleno |
| `estilo.puntos(n, actual, x, y)` | puntos de página (`actual` puede ser decimal) |
| `estilo.icono(nombre, x, y, tamaño, color)` | iconos hechos con formas (`estilo.iconos`) |
| `estilo.tiempo(cielo, x, y, tamaño, dia)` | iconos del tiempo (`estilo.tiempos`) |
| `estilo.boton(texto, x, y, ancho, alto, {primario})` | botón píldora; `true` al tocarlo |
| `estilo.botonRedondo(icono, x, y, radio, {estilo})` | `"suave"`, `"acento"` o `"blanco"` |
| `estilo.interruptor(x, y, encendido)` | interruptor; `true` al tocarlo |
| `estilo.hora()`, `estilo.fecha()`, `estilo.horaEnPalabras()` | textos de reloj en español |
| `estilo.recortar(t, ancho, size, font)`, `estilo.ajustar(...)`, `estilo.medir(...)` | medir y encajar textos |
| `estilo.colores`, `estilo.acento` | colores del estilo (`texto`, `sub`, `tenue`, `azul`, `amarillo`...) |

```js
nioro.onUpdate(() => {
  estilo.usar({ tema: "Azul noche", acento: "Cian" });
  estilo.fondo();
  estilo.tarjeta(20, 20, 300, 150);
  const y = estilo.titulo("Batería", 34, 34, estilo.colores.verde);
  estilo.anillo(90, y + 45, 40, 0.8, estilo.colores.verde, { texto: "80 %" });
  if (estilo.botonRedondo("reproducir", 240, y + 45, 26, { estilo: "blanco" })) audio.play("click");
});
```

## Internet (`net`)

```js
const r = await net.request({ url: "https://...", method: "POST", headers: { "content-type": "application/json" }, body: "{}" });
console.log(r.status, r.body, r.error);
```

Usa la conexión del sistema (WinHTTP en Windows, curl en Mac/Linux, Java en Android) y no
congela el juego.

## Sistema (`system`, `files`)

```js
system.buildApk(carpeta, "Mi Juego")    // compila un APK (devuelve la ruta o "ERROR: ...")
system.exportProject(carpeta, "Mi Juego")  // .zip para Windows / Mac / Linux
system.clipboard = "texto"; system.open(ruta);
files.read(ruta); files.write(ruta, texto); files.list(carpeta); files.projectsDir
nioro.include("otro.js")                 // carga otro archivo del juego
```
