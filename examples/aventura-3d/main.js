// Aventura 3D: una ardilla salta entre islas flotantes y recoge estrellas.
// Controles: joystick (abajo a la izquierda) + boton Saltar, o WASD / flechas + ESPACIO.
// Usa fisica, particulas, sonido, musica y la interfaz tactil del motor.

scene.environment.sky([0.22, 0.38, 0.85], [0.98, 0.68, 0.6], [0.45, 0.38, 0.55]);
scene.environment.fog(0.005);
scene.light.set([-0.5, -0.9, -0.35], [1, 0.9, 0.8], 3.2);
physics.gravity(0, -20, 0);

// ---------------------------------------------------------------- Islas
const ISLAS = [
  [0, 0, 0, 7], [7, 1.2, -6, 4.5], [0, 2.4, -13, 5], [-8, 3.2, -9, 4], [-12, 4.5, -1, 4.5],
  [-6, 5.5, 6, 4], [3, 6.8, 9, 5], [12, 7.5, 3, 4], [14, 9, -8, 5.5],
];
const islas = ISLAS.map(([x, y, z, d], i) => {
  const cesped = scene.create("cylinder", {
    position: [x, y - 0.25, z], scale: [d, 0.5, d],
    material: i % 3 === 0 ? "Vegetación/Césped/Claro" : i % 3 === 1 ? "Vegetación/Lima" : "Vegetación/Musgo",
    body: { static: true, shape: "box", size: [d * 0.86, 0.5, d * 0.86] },
  });
  scene.create("cone", { position: [x, y - 0.5 - d * 0.45, z], scale: [d * 0.95, d * 0.9, d * 0.95], rotation: [Math.PI, 0, 0],
                         material: "Suelo/Tierra/Oscuro" });
  // Decoracion: rocas y "arboles" pastel.
  for (let k = 0; k < 3; ++k) {
    const a = i * 1.7 + k * 2.1, r = d * 0.32;
    if (k === 0) scene.create("sphere", { position: [x + Math.cos(a) * r, y + 0.2, z + Math.sin(a) * r], scale: 0.6, material: "Piedra/Granito/Claro" });
    else {
      scene.create("cylinder", { position: [x + Math.cos(a) * r, y + 0.6, z + Math.sin(a) * r], scale: [0.25, 1.2, 0.25], material: "Madera/Cerezo" });
      scene.create("sphere", { position: [x + Math.cos(a) * r, y + 1.6, z + Math.sin(a) * r], scale: 1.4,
                               material: k === 1 ? "Plástico/Morado/Muy Claro/Mate" : "Plástico/Rojo/Muy Claro/Mate" });
    }
  }
  return cesped;
});

// Plataforma que se mueve (cinematica: la movemos nosotros y empuja al jugador).
const movil = scene.create("cube", { position: [7, 4.5, 6], scale: [2.5, 0.4, 2.5], material: "Mármol/Rosa/Pulido",
                                     body: { kinematic: true } });

// ---------------------------------------------------------------- Jugador
const jugador = scene.create("sphere", { position: [0, 2, 0], scale: 1, material: "Tela/Naranja/Claro",
                                         body: { mass: 1, friction: 0, shape: "sphere" } });
const partes = {
  cabeza: scene.create("sphere", { scale: 0.75, material: "Tela/Naranja/Claro" }),
  orejaI: scene.create("cone", { scale: [0.25, 0.35, 0.25], material: "Tela/Naranja" }),
  orejaD: scene.create("cone", { scale: [0.25, 0.35, 0.25], material: "Tela/Naranja" }),
  ojoI: scene.create("sphere", { scale: 0.13, material: "Plástico/Negro/Pulido" }),
  ojoD: scene.create("sphere", { scale: 0.13, material: "Plástico/Negro/Pulido" }),
  panza: scene.create("sphere", { scale: [0.7, 0.75, 0.4], material: "Tela/Blanco" }),
  cola: scene.create("sphere", { scale: [0.55, 1.1, 0.55], material: "Tela/Naranja/Oscuro" }),
};
// Coloca cada parte respecto al cuerpo, girada segun hacia donde mira.
function colocar(e, ox, oy, oz, yaw, extraRot) {
  const c = Math.cos(yaw), s = Math.sin(yaw);
  const p = jugador.position;
  e.setPosition(p.x + ox * c + oz * s, p.y + oy, p.z - ox * s + oz * c);
  e.setRotation(extraRot || 0, yaw, 0);
}
let mira = 0, aplastar = 0;
function vestir(t) {
  const sq = 1 - aplastar * 0.25;
  colocar(partes.cabeza, 0, 0.72 * sq, 0.05, mira);
  colocar(partes.orejaI, -0.22, 1.12 * sq, 0, mira);
  colocar(partes.orejaD, 0.22, 1.12 * sq, 0, mira);
  colocar(partes.ojoI, -0.14, 0.78 * sq, 0.33, mira);
  colocar(partes.ojoD, 0.14, 0.78 * sq, 0.33, mira);
  colocar(partes.panza, 0, -0.02, 0.22, mira);
  colocar(partes.cola, 0, 0.45 + Math.sin(t * 6) * 0.05, -0.55, mira, -0.5);
  jugador.setScale(1 + aplastar * 0.2, 1 - aplastar * 0.25, 1 + aplastar * 0.2);
}

// ---------------------------------------------------------------- Estrellas
const POS_ESTRELLAS = [[7, 2.6, -6], [0, 3.8, -13], [-8, 4.6, -9], [-12, 5.9, -1], [-6, 6.9, 6],
                       [7, 6.2, 6], [3, 8.2, 9], [12, 8.9, 3], [14, 10.4, -8], [0, 1.6, -3]];
const estrellas = POS_ESTRELLAS.map((p) => {
  const e = scene.create("torus", { position: p, scale: 0.8, material: "Metal/Oro/Pulido", body: { static: true, trigger: true, shape: "sphere", size: [1.1, 1.1, 1.1] } });
  e.brillo = particles.emitter({ position: p, rate: 8, color: [1, 0.85, 0.3], size: 0.18, life: 0.8, speed: 0.6,
                                 shape: "star", area: [0.8, 0.8, 0.8] });
  e.recogida = false;
  return e;
});
let recogidas = 0, mensaje = "", mensajeT = 0, ganado = false;

jugador.onCollide((otro) => {
  if (!otro) return;
  const est = estrellas.find((e) => e === otro);
  if (est && !est.recogida) {
    est.recogida = true;
    recogidas++;
    audio.play("moneda");
    particles.burst({ position: est.position.toArray(), count: 50, color: [1, 0.85, 0.2], colorEnd: [1, 0.4, 0.1],
                      size: 0.3, speed: 6, shape: "star", life: 0.9, gravity: [0, -6, 0] });
    est.brillo.remove();
    est.destroy();
    mensaje = recogidas + " / " + estrellas.length + " estrellas";
    mensajeT = 2;
    if (recogidas === estrellas.length) ganar();
  }
});

function ganar() {
  ganado = true;
  audio.stopMusic();
  audio.play("ganar");
  particles.emitter({ position: [0, 12, -2], rate: 120, color: [1, 1, 0.6], colorEnd: [1, 0.5, 0.8], size: 0.5,
                      speed: 9, life: 2, shape: "star", gravity: [0, -3, 0] });
  scene.environment.sky([0.55, 0.6, 1.0], [1.0, 0.9, 0.7], [0.6, 0.55, 0.7]);
}

// Polvo al caer
let enSueloAntes = true;

// ---------------------------------------------------------------- Musica
audio.music({
  bpm: 100, steps: 2,
  tracks: [
    { wave: "triangle", volume: 0.22, notes: "G4 . B4 . D5 . B4 . C5 . E5 . G5:2 E5:2 D5 . B4 . G4 . A4 . B4:4 . . . ." },
    { wave: "sine", volume: 0.3, notes: "G2:4 G2:4 C3:4 C3:4 G2:4 D3:4 G2:8" },
    { wave: "square", volume: 0.05, duty: 0.125, notes: "D6 . . D6 . . B5 . D6 . . D6 . . G5 . D6 . . D6 . . B5 . E6 . . D6 . . B5 ." },
  ],
}, { volume: 0.45 });

// ---------------------------------------------------------------- Bucle
let camPos = [0, 6, 10], inicio = [0, 2, 0];
nioro.onUpdate((dt) => {
  const t = nioro.time;
  const W = nioro.width, H = nioro.height, s = Math.min(W, H) / 540;

  // Plataforma movil
  const vx = Math.cos(t * 0.8) * 3;
  movil.body.velocity.set(vx, 0, 0);

  // Controles
  const joy = ui.joystick("mover", 130 * s, H - 140 * s, 85 * s);
  let mx = joy.x, mz = -joy.y;
  if (input.key("A") || input.key("ArrowLeft")) mx -= 1;
  if (input.key("D") || input.key("ArrowRight")) mx += 1;
  if (input.key("W") || input.key("ArrowUp")) mz -= 1;
  if (input.key("S") || input.key("ArrowDown")) mz += 1;
  const l = Math.hypot(mx, mz);
  if (l > 1) { mx /= l; mz /= l; }

  const b = jugador.body;
  const vel = 6.5;
  // Sobre la plataforma movil, hereda su velocidad.
  const sobreMovil = b.onGround && Math.abs(jugador.position.x - movil.position.x) < 1.6 &&
                     Math.abs(jugador.position.z - movil.position.z) < 1.6 && jugador.position.y > movil.position.y;
  b.velocity.x = mx * vel + (sobreMovil ? vx : 0);
  b.velocity.z = mz * vel;
  if (l > 0.1) mira = Math.atan2(mx, mz);

  const saltar = ui.button("Saltar", W - 230 * s, H - 200 * s, 190 * s, 120 * s,
                           { background: [1, 1, 1, 0.22], size: 26 * s, shadow: true }) || input.keyPressed("Space");
  if (saltar && b.onGround) {
    b.velocity.y = 9.5;
    audio.play("salto", { volume: 0.6 });
  }

  // Aplastado al aterrizar + polvo
  if (b.onGround && !enSueloAntes) {
    aplastar = 1;
    audio.play("paso");
    particles.burst({ position: [jugador.position.x, jugador.position.y - 0.45, jugador.position.z], count: 12,
                      color: [0.9, 0.85, 0.75], size: 0.35, sizeEnd: 0.6, alpha: 0.6, speed: 1.8,
                      direction: [0, 0.3, 0], spread: 1, life: 0.5, additive: false });
  }
  enSueloAntes = b.onGround;
  aplastar = Math.max(0, aplastar - dt * 5);
  if (b.onGround) inicio = [jugador.position.x, jugador.position.y + 0.5, jugador.position.z];

  // Caida al vacio
  if (jugador.position.y < -15) {
    audio.play("perder", { volume: 0.5 });
    jugador.setPosition(0, 2, 0);
    b.velocity.set(0, 0, 0);
    mensaje = "¡Cuidado con el vacío!";
    mensajeT = 2;
  }
  vestir(t);

  // Estrellas que giran
  for (const e of estrellas) if (!e.recogida) { e.rotation.y = t * 2; e.rotation.x = Math.sin(t) * 0.3; }

  // Camara en tercera persona (suave)
  const p = jugador.position;
  const objetivo = [p.x, p.y + 4.5, p.z + 9];
  const k = Math.min(1, dt * 4);
  for (let i = 0; i < 3; ++i) camPos[i] += (objetivo[i] - camPos[i]) * k;
  scene.camera.set(camPos, [p.x, p.y + 0.8, p.z - 2], 55);

  // Interfaz
  ui.image("icono_estrella", 20 * s, 20 * s, 44 * s, 44 * s);
  ui.text(recogidas + " / " + estrellas.length, 74 * s, 30 * s, { size: 28 * s, shadow: true });
  if (mensajeT > 0) {
    mensajeT -= dt;
    ui.text(mensaje, W / 2, 90 * s, { size: 24 * s, align: "center", shadow: true, color: [1, 1, 1, Math.min(1, mensajeT)] });
  }
  if (ganado) {
    ui.text("¡Has devuelto la luz a la estrella!", W / 2, H * 0.3, { size: 26 * s, align: "center", shadow: true, color: [1, 0.95, 0.5] });
  }
});

images.draw("icono_estrella", [
  "....a....", "....a....", "...aaa...", "aaaaaaaaa", ".aaaaaaa.", "..aaaaa..", "..aa.aa..", ".aa...aa.", ".a.....a.",
], { a: "#ffd23f" });
