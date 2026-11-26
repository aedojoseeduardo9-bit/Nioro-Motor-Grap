# Biblioteca de materiales

Nioro Motor Grap incluye **64.000 materiales PBR** listos para usar. No son archivos ni
texturas: cada material es un conjunto de parámetros que el shader convierte en
superficie en la GPU (patrones procedurales 3D). Por eso pesan **0 bytes** en el APK y se ven
nítidos a cualquier distancia.

## Cómo se forman

`Familia / Tinte / Tono / Acabado / Escala / Edad`

| Dimensión | Opciones |
|---|---|
| **Familia (20)** | Metal, Metal Cepillado, Óxido, Madera, Tarima, Piedra, Mármol, Ladrillo, Baldosa, Tela, Plástico, Goma, Cerámica, Suelo, Vegetación, Hielo, Cuero, Hormigón, Fibra de Carbono, Neón |
| **Tinte (8 por familia)** | p. ej. Metal: Oro, Plata, Cobre, Bronce, Hierro, Cromo, Titanio, Latón · Madera: Roble, Pino, Nogal, Cerezo, Ébano, Arce, Caoba, Bambú |
| **Tono (5)** | Muy Claro, Claro, Medio, Oscuro, Muy Oscuro |
| **Acabado (5)** | Pulido, Satinado, Natural, Mate, Rugoso |
| **Escala (4)** | Fina, Normal, Grande, Enorme |
| **Edad (4)** | Nuevo, Usado, Viejo, Antiguo (suciedad, arañazos, menos brillo) |

20 × 8 × 5 × 5 × 4 × 4 = **64.000**

## Buscar materiales

Desde JavaScript se puede usar el nombre completo o solo una parte; lo que falte toma el
valor por defecto (Medio / Natural / Normal / Nuevo). No distingue mayúsculas ni tildes:

```js
scene.create("cube", { material: "oro" });                        // Metal/Oro/Medio/Natural/Normal/Nuevo
scene.create("cube", { material: "marmol carrara pulido" });
scene.create("cube", { material: "Madera/Nogal/Muy Oscuro/Mate/Grande/Antiguo" });
```

Desde la terminal:

```bash
python3 tools/nioro.py materials search ladrillo antiguo --limit 10
```

```bash
python3 tools/nioro.py materials export catalogo.json
```

## Patrones del shader

Liso, Ruido (piedra/tierra), Madera (anillos y veta), Mármol (vetas), Ladrillo/Tarima,
Baldosas, Tela, Metal cepillado, Óxido (zonas oxidadas sin brillo metálico) y Sarga
(fibra de carbono). Para añadir una familia nueva se edita la tabla en
`engine/src/material/MaterialLibrary.cpp`; si necesita un patrón nuevo, se añade en el
shader de `engine/src/render/Renderer.cpp`.
