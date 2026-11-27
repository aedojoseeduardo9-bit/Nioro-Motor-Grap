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

La fuente actual es de píxeles y solo ASCII: las tildes se muestran sin tilde. Una fuente
con tildes y diseño propio está en la lista de pedidos.

## Guardar datos

```js
let record = storage.get("record", 0);   // valor por defecto si no existe
storage.set("record", 25);               // se guarda al instante en el dispositivo
storage.remove("record");
```

Se guarda cualquier dato que se pueda pasar a JSON (números, textos, listas, objetos).
En PC va a `~/.nioro/<juego>.json`; en Android, a la memoria interna de la app.
