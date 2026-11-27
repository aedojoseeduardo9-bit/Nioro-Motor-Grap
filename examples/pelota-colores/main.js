// Pelota de Colores - juego 2D de ejemplo (estilo "toca para saltar").
// Toca la pantalla (o ESPACIO) para impulsar la pelota. Solo puedes cruzar
// la parte de los obstaculos que tenga el mismo color que tu pelota.
// El orbe blanco cambia el color de la pelota. Se guarda el record.

const COLORES = ["Neón/Rojo", "Neón/Amarillo", "Neón/Azul", "Neón/Morado"];
const RGB = [[1, 0.25, 0.3], [1, 0.85, 0.2], [0.3, 0.6, 1], [0.7, 0.35, 1]];
const GRAVEDAD = -24, IMPULSO = 9, RADIO_PELOTA = 0.28;
const SEPARACION = 7.5;          // distancia entre obstaculos
const ALTO_VISTA = 16;           // unidades visibles en vertical

scene.environment.background([0.13, 0.11, 0.2]);

// unlit: colores puros, sin luz ni sombras (estilo 2D).
const pelota = scene.create("disc", { scale: RADIO_PELOTA * 2, unlit: true });

// Estela que sigue a la pelota (particulas).
let estela = null;
function ponerEstela() {
  if (estela) estela.remove();
  estela = particles.emitter({
    follow: pelota, rate: 60, color: RGB[colorPelota], size: 0.32, sizeEnd: 0, life: 0.35,
    speed: 0.2, spread: 1, flat: true, shape: "circle", alpha: 0.6,
  });
}

// Musica de fondo creada con notas (sintetizada por el motor).
const MUSICA = {
  bpm: 128, steps: 2,
  tracks: [
    { wave: "square", volume: 0.12, duty: 0.25, notes: "E5 . G5 . B5 . G5 . A5 . C6 . B5 . G5 . E5 . G5 . B5 . E6 . D6 . B5 . G5 . A5 ." },
    { wave: "triangle", volume: 0.3, notes: "E3:4 E3:4 A2:4 A2:4 C3:4 C3:4 D3:4 B2:4" },
    { wave: "noise", volume: 0.05, notes: "C6 . C6 C6 C6 . C6 C6 C6 . C6 C6 C6 . C6 C6 C6 . C6 C6 C6 . C6 C6 C6 . C6 C6 C6 . C6 C6" },
  ],
};

let estado = "inicio";           // inicio | jugando | fin
let y, vy, camY, colorPelota, puntos, siguienteY, obstaculos;
let record = storage.get("record", 0);

function ponerColorPelota(i) {
  colorPelota = i;
  pelota.setMaterial(COLORES[i]);
  ponerEstela();
}

// --- Obstaculos -----------------------------------------------------------
function crearAnillo(cy) {
  const radio = 2.3, piezas = [];
  for (let i = 0; i < 4; ++i)
    piezas.push(scene.create("arc", { angle: 90, scale: radio * 2, position: [0, cy, 0], material: COLORES[i], unlit: true }));
  const vel = (Math.random() < 0.5 ? -1 : 1) * (1.2 + Math.min(puntos, 20) * 0.06);
  return { tipo: "anillo", y: cy, radio, grosor: radio * 0.18, piezas, giro: Math.random() * 6.28, vel, contado: false };
}

function crearBarra(cy) {
  const ancho = 2.6, piezas = [];
  for (let i = 0; i < 8; ++i)
    piezas.push(scene.create("quad", { scale: [ancho, 0.35, 1], position: [0, cy, 0], material: COLORES[i % 4], unlit: true }));
  const vel = (Math.random() < 0.5 ? -1 : 1) * (2 + Math.min(puntos, 20) * 0.1);
  return { tipo: "barra", y: cy, ancho, grosor: 0.35, piezas, desp: 0, vel, contado: false };
}

function crearOrbe(cy) {
  return { tipo: "orbe", y: cy, pieza: scene.create("disc", { scale: 0.5, position: [0, cy, 0], material: "Neón/Blanco", unlit: true }) };
}

function generarHasta(limite) {
  while (siguienteY < limite) {
    obstaculos.push(puntos < 3 || Math.random() < 0.65 ? crearAnillo(siguienteY) : crearBarra(siguienteY));
    obstaculos.push(crearOrbe(siguienteY + SEPARACION / 2));
    siguienteY += SEPARACION;
  }
}

function borrar(o) {
  if (o.piezas) for (const p of o.piezas) p.destroy();
  if (o.pieza) o.pieza.destroy();
}

// Color del obstaculo justo en x = 0 a la altura de la pelota (o -1 si no toca).
function colorEnPelota(o) {
  const dy = y - o.y;
  if (o.tipo === "anillo") {
    const dist = Math.abs(dy);
    if (Math.abs(dist - (o.radio - o.grosor / 2)) > o.grosor / 2 + RADIO_PELOTA) return -1;
    let ang = (dy > 0 ? Math.PI / 2 : -Math.PI / 2) - o.giro;
    ang = ((ang % (2 * Math.PI)) + 2 * Math.PI) % (2 * Math.PI);
    return Math.floor(ang / (Math.PI / 2)) % 4;
  }
  if (o.tipo === "barra") {
    if (Math.abs(dy) > o.grosor / 2 + RADIO_PELOTA) return -1;
    const total = o.ancho * 4;
    let x = ((-o.desp % total) + total) % total;
    return Math.floor(x / o.ancho) % 4;
  }
  return -1;
}

function actualizarObstaculo(o, dt) {
  if (o.tipo === "anillo") {
    o.giro += o.vel * dt;
    o.piezas.forEach((p, i) => { p.rotation.z = o.giro + i * Math.PI / 2; });
  } else if (o.tipo === "barra") {
    o.desp += o.vel * dt;
    const total = o.ancho * 4;
    o.piezas.forEach((p, i) => {
      let x = ((o.desp + i * o.ancho) % (total * 2) + total * 2) % (total * 2) - total + o.ancho / 2;
      p.position.x = x;
    });
  } else if (o.tipo === "orbe") {
    o.pieza.scale.set(0.5 + Math.sin(nioro.time * 6) * 0.06, 0.5 + Math.sin(nioro.time * 6) * 0.06, 1);
  }
}

// --- Partida --------------------------------------------------------------
function reiniciar() {
  if (obstaculos) obstaculos.forEach(borrar);
  obstaculos = [];
  y = -3; vy = 0; camY = 0; puntos = 0; siguienteY = 4;
  ponerColorPelota(Math.floor(Math.random() * 4));
  pelota.visible = true;
  pelota.setPosition(0, y, 0.1);
  generarHasta(camY + ALTO_VISTA);
  scene.camera.set2D(0, camY, ALTO_VISTA);
}

function perder() {
  estado = "fin";
  pelota.visible = false;
  audio.play("explosion");
  audio.stopMusic();
  // Explosion en los 4 colores.
  for (let k = 0; k < 4; ++k)
    particles.burst({ position: [0, y, 0.3], count: 25, color: RGB[k], speed: 6, speedRandom: 0.8,
                      flat: true, shape: "circle", size: 0.22, sizeEnd: 0.05, life: 0.9, gravity: [0, -8, 0] });
  if (puntos > record) { record = puntos; storage.set("record", record); }
}

reiniciar();

nioro.onUpdate((dt) => {
  const toque = input.tapped || input.keyPressed("Space") || input.keyPressed("ArrowUp");

  if (estado !== "jugando") {
    for (const o of obstaculos) actualizarObstaculo(o, dt);
    if (toque) {
      if (estado === "fin") reiniciar();
      estado = "jugando";
      vy = IMPULSO;
      audio.music(MUSICA, { volume: 0.4 });
      audio.play("salto");
    }
  } else {
    if (toque) { vy = IMPULSO; audio.play("salto", { volume: 0.5 }); }
    vy += GRAVEDAD * dt;
    y += vy * dt;
    pelota.position.y = y;

    camY = Math.max(camY, y + 1.5);
    scene.camera.set2D(0, camY, ALTO_VISTA);
    generarHasta(camY + ALTO_VISTA);

    for (let i = obstaculos.length - 1; i >= 0; --i) {
      const o = obstaculos[i];
      actualizarObstaculo(o, dt);
      if (o.tipo === "orbe" && Math.abs(y - o.y) < 0.55) {
        let nuevo;
        do { nuevo = Math.floor(Math.random() * 4); } while (nuevo === colorPelota);
        ponerColorPelota(nuevo);
        audio.play("cambio");
        particles.burst({ position: [0, o.y, 0.2], count: 30, color: RGB[nuevo], speed: 4, flat: true,
                          shape: "star", size: 0.25, life: 0.5 });
        borrar(o); obstaculos.splice(i, 1);
        continue;
      }
      const c = colorEnPelota(o);
      if (c >= 0 && c !== colorPelota) { perder(); break; }
      if (!o.contado && o.tipo !== "orbe" && y > o.y + (o.radio || 0)) {
        o.contado = true; puntos++;
        audio.play("punto", { pitch: 1 + Math.min(puntos, 20) * 0.02 });
      }
      if (o.y < camY - ALTO_VISTA) { borrar(o); obstaculos.splice(i, 1); }
    }
    if (y < camY - ALTO_VISTA / 2 - 1) perder();
  }

  // --- Interfaz ---
  const W = nioro.width, H = nioro.height, s = Math.min(W / 540, H / 960);
  if (estado === "jugando") {
    ui.text(String(puntos), W / 2, 30 * s, { size: 64 * s, align: "center", shadow: true });
  } else {
    ui.rect(0, 0, W, H, [0, 0, 0, 0.45]);
    const titulo = estado === "inicio" ? "PELOTA DE COLORES" : "FIN DE LA PARTIDA";
    ui.text(titulo, W / 2, H * 0.22, { size: 30 * s, align: "center", color: RGB[colorPelota] });
    if (estado === "fin") ui.text("Puntos: " + puntos, W / 2, H * 0.36, { size: 32 * s, align: "center" });
    ui.text("Récord: " + record, W / 2, H * 0.44, { size: 26 * s, align: "center", color: [1, 1, 1, 0.8] });
    ui.text("Toca la pantalla para " + (estado === "inicio" ? "empezar" : "reintentar"), W / 2, H * 0.62,
            { size: 20 * s, align: "center", color: [1, 1, 1, 0.9] });
  }
});
