// Hola Cubo: el ejemplo mas simple de Nioro Motor Grap.
scene.camera.set([0, 2.2, 5], [0, 0.4, 0], 55);
scene.light.set([-0.5, -1, -0.4], [1, 0.95, 0.88], 3.2);

scene.create("plane", { scale: [20, 1, 20], material: "Baldosa/Gris/Oscuro/Pulido/Grande" });

const cubo = scene.create("cube", {
  position: [0, 0.8, 0],
  scale: 1.2,
  material: "Metal/Oro/Pulido",
});

// Anillo plano que orbita alrededor del cubo.
const anillo = scene.create("ring", {
  position: [0, 0.9, 0],
  scale: 3.4,
  material: "Neón/Azul",
});

nioro.onStart(() => {
  console.log("Hola desde JavaScript. Materiales disponibles:", materials.count);
});

nioro.onUpdate((dt) => {
  const t = nioro.time;
  cubo.rotation.y += dt * 0.8;
  cubo.rotation.x = Math.sin(t * 0.7) * 0.4;
  cubo.position.y = 0.9 + Math.sin(t * 2) * 0.15;
  anillo.rotation.x = 0.35 + Math.sin(t) * 0.15;
  anillo.rotation.y = t * 0.5;
});
