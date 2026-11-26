// Galeria de materiales: muestra una esfera por cada familia de la biblioteca.
// Pulsa ESPACIO (o toca la pantalla) para ver otros tintes al azar.
const familias = [
  "Metal/Oro", "Metal Cepillado/Cromo", "Óxido/Hierro/Viejo", "Madera/Nogal",
  "Tarima/Roble", "Piedra/Granito", "Mármol/Carrara/Pulido", "Ladrillo/Rojo",
  "Baldosa/Azul", "Tela/Rojo", "Plástico/Amarillo", "Goma/Negro",
  "Cerámica/Blanco", "Suelo/Tierra", "Vegetación/Césped", "Hielo/Glaciar",
  "Cuero/Coñac", "Hormigón/Gris", "Fibra de Carbono/Negro", "Neón/Morado",
];

scene.camera.set([0, 6.5, 10.5], [0, 0, 0.4], 45);
scene.light.set([-0.4, -1, -0.6], [1, 0.97, 0.92], 3.0);
scene.create("plane", { scale: [40, 1, 40], material: "Hormigón/Oscuro/Liso" });

const cols = 5;
const esferas = familias.map((nombre, i) => {
  const x = (i % cols - (cols - 1) / 2) * 2.1;
  const z = (Math.floor(i / cols) - 1.5) * 2.1;
  const e = scene.create("sphere", { position: [x, 0.8, z], scale: 1.6, material: nombre });
  console.log(materials.name(e.material));
  return e;
});

let antes = false;
nioro.onUpdate((dt) => {
  for (const e of esferas) e.rotation.y += dt * 0.3;
  const ahora = input.key("Space") || input.pointer.down;
  if (ahora && !antes) {
    for (const e of esferas) {
      // Mismo tipo de material, otro tinte/tono/acabado al azar.
      const base = materials.name(e.material).split("/")[0];
      const opciones = materials.search(base, 5000);
      e.material = opciones[Math.floor(Math.random() * opciones.length)];
    }
  }
  antes = ahora;
});
