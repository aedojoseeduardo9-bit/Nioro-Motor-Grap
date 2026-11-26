// Esquiva: juego completo de ejemplo.
// Mueve la esfera con FLECHAS / A-D o tocando la mitad izquierda/derecha
// de la pantalla. Esquiva los bloques que caen. ESPACIO o toque = reiniciar.
scene.camera.set([0, 7, 9], [0, 0, -2], 50);
scene.light.set([-0.3, -1, -0.5], [1, 0.95, 0.9], 3.0);
scene.environment.sky([0.05, 0.05, 0.15], [0.35, 0.2, 0.45], [0.05, 0.05, 0.08]);
scene.environment.fog(0.03);

const ANCHO = 5;
scene.create("plane", { scale: [ANCHO * 2 + 2, 1, 40], position: [0, 0, -8], material: "Baldosa/Negro/Pulido/Grande" });
for (const lado of [-1, 1]) {
  scene.create("cube", { position: [lado * (ANCHO + 0.75), 0.25, -8], scale: [0.3, 0.5, 40], material: "Neón/Azul" });
}

const jugador = scene.create("sphere", { position: [0, 0.5, 2], scale: 0.9, material: "Metal/Cromo/Pulido" });

const bloques = [];
const materialesBloque = ["Neón/Rojo", "Neón/Naranja", "Neón/Morado", "Neón/Amarillo"];
let puntos = 0, vivo = true, tiempoSiguiente = 0, velocidad = 8;

function reiniciar() {
  for (const b of bloques) b.destroy();
  bloques.length = 0;
  puntos = 0; vivo = true; velocidad = 8;
  jugador.setPosition(0, 0.5, 2);
  jugador.setMaterial("Metal/Cromo/Pulido");
  console.log("¡A jugar!");
}

function crearBloque() {
  const x = (Math.random() * 2 - 1) * (ANCHO - 0.5);
  const m = materialesBloque[Math.floor(Math.random() * materialesBloque.length)];
  bloques.push(scene.create("cube", { position: [x, 0.5, -26], scale: [1, 1, 1], material: m }));
}

nioro.onUpdate((dt) => {
  const p = input.pointer;
  const izquierda = input.key("ArrowLeft") || input.key("A") || (p.down && p.x < nioro.width / 2);
  const derecha = input.key("ArrowRight") || input.key("D") || (p.down && p.x >= nioro.width / 2);

  if (!vivo) {
    if (input.key("Space") || p.down) reiniciar();
    jugador.rotation.y += dt;
    return;
  }

  let x = jugador.position.x;
  if (izquierda) x -= 7 * dt;
  if (derecha) x += 7 * dt;
  x = Math.max(-ANCHO + 0.5, Math.min(ANCHO - 0.5, x));
  jugador.position.x = x;
  jugador.rotation.z -= (derecha - izquierda) * dt * 6;

  tiempoSiguiente -= dt;
  if (tiempoSiguiente <= 0) {
    crearBloque();
    tiempoSiguiente = Math.max(0.25, 0.9 - puntos * 0.01);
  }
  velocidad += dt * 0.2;

  for (let i = bloques.length - 1; i >= 0; --i) {
    const b = bloques[i];
    b.position.z += velocidad * dt;
    b.rotation.y += dt * 2;
    if (b.distanceTo(jugador) < 0.95) {
      vivo = false;
      jugador.setMaterial("Óxido/Hierro/Antiguo");
      console.log("¡Choque! Puntos:", puntos, "- pulsa ESPACIO o toca para reiniciar");
    }
    if (b.position.z > 6) {
      b.destroy();
      bloques.splice(i, 1);
      puntos++;
    }
  }
});
