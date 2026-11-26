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

Formas: `cube`, `sphere`, `plane`, `cylinder`, `cone`, `torus`, `ring`
(también en español: `cubo`, `esfera`, `plano`, `cilindro`, `cono`, `toro`, `aro`).

| | |
|---|---|
| `scene.count` | número de entidades vivas |
| `scene.clear()` | borra todo |
| `scene.camera.set([x,y,z], [objetivoX,Y,Z], fov)` | coloca la cámara |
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
input.key("ArrowLeft")   // true si está pulsada
input.pointer            // { x, y, down } - ratón o dedo
```

Teclas: `"A"`–`"Z"`, `"0"`–`"9"`, `"Space"`, `"Enter"`, `"Escape"`, `"ArrowLeft"`,
`"ArrowRight"`, `"ArrowUp"`, `"ArrowDown"`, `"Shift"`, `"Ctrl"`, `"Tab"`, `"Backspace"`.
