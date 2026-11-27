// Mascota: cuida a una ardilla (estilo "mascota virtual").
// Todo esta creado desde cero en este archivo: dibujos (pixel art en texto),
// sonidos (sintetizados), particulas y guardado. Sin archivos externos.
//
// Toca a la ardilla para darle carino. Botones: Comer, Banar, Dormir, Jugar.
// Sus necesidades bajan con el tiempo real, incluso con el juego cerrado.

// ---------------------------------------------------------------- Dibujos
const PALETA = {
  o: "#3b2314", b: "#c47a3a", l: "#f2d3a0", t: "#a8622c", e: "#1a1a1a",
  w: "#ffffff", p: "#f28fa0", n: "#5a3020", z: "#2b1a0e",
};
const CUERPO = [
  "........................",
  "................oooo....",
  "..oo...oo......otttto...",
  ".obbo.obbo....otttttto..",
  ".obpbobpbo...ottttttto..",
  ".obbbbbbbo...otttlttto..",
  "obbbbbbbbbo..ottllltto..",
  "@@@@@@@@@@@@.ottllltto..",
  "############.ottltttto..",
  "obbwwbbwwbbo..ottttto...",
  "obppbnnbppbo..otttto....",
  ".obbbbbbbbo...ottto.....",
  "..obbbbbbo...ottto......",
  "..obllllbo..otttto......",
  ".obllllllbo.ottto.......",
  ".obllllllbootttto.......",
  ".obllllllbottto.........",
  ".obblllllbotto..........",
  "..obbllbbotto...........",
  "..obbbbbboo.............",
  "..obbo.obbo.............",
  "..oooo.oooo.............",
];
// Ojos (filas 7 y 8) para cada expresion.
const OJOS = {
  normal: ["obbwwbbwwbbo", "obbwebbwebbo"],
  parpadeo: ["obbbbbbbbbbo", "obbzzbbzzbbo"],
  feliz: ["obbzbbbbzbbo", "obzbzbbzbzbo"],
  dormido: ["obbbbbbbbbbo", "obzzzbbzzzbo"],
  triste: ["obbwwbbwwbbo", "obbewbbewbbo"],
};
function dibujarPip(nombre, ojos) {
  const filas = CUERPO.map((f) => f.replace(/@+/, ojos[0]).replace(/#+/, ojos[1]));
  images.draw(nombre, filas, PALETA);
}
for (const k in OJOS) dibujarPip("pip_" + k, OJOS[k]);

images.draw("bellota", [
  "...oo...", "..obbo..", ".oooooo.", "onnnnnno",
  ".obbbbo.", ".obbbbo.", "..obbo..", "...oo...",
], { o: "#3b2314", b: "#c47a3a", n: "#6b4423" });
images.draw("gota", [
  "...a....", "...a....", "..aaa...", "..aba...", ".aaaba..", ".aaaaa..", "..aaa...", "........",
], { a: "#4fa8ff", b: "#d8f0ff" });
images.draw("luna", [
  "..aaa...", ".aa.....", "aa......", "aa......", "aa......", ".aa.....", "..aaa...", "........",
], { a: "#ffe680" });
images.draw("estrella", [
  "...a....", "...a....", "aaaaaaa.", ".aaaaa..", "..aaa...", ".aa.aa..", ".a...a..", "........",
], { a: "#ffd23f" });
images.draw("corazon", [
  ".aa.aa..", "aaaaaaa.", "aaaaaaa.", ".aaaaa..", "..aaa...", "...a....", "........", "........",
], { a: "#ff5a7a" });
// Fondo: pared con degradado y suelo de madera, generados con funciones.
images.generate("pared", 4, 64, (x, y) => [0.98 - y * 0.003, 0.86 - y * 0.002, 0.72, 1]);
images.generate("suelo", 64, 16, (x, y) => {
  const tabla = Math.floor(y / 4), veta = Math.sin(x * 0.7 + tabla * 3) * 0.04;
  const borde = y % 4 === 0 ? 0.75 : 1;
  return [(0.62 + veta) * borde, (0.4 + veta) * borde, 0.24 * borde, 1];
}, { smooth: false });

// ---------------------------------------------------------------- Escena
scene.camera.set2D(0, 0, 10);
scene.environment.background([0.97, 0.85, 0.7]);
const pared = scene.create("sprite", { image: "pared", scale: [30, 10, 1], position: [0, 1, -2], pixelArt: false });
const suelo = scene.create("sprite", { image: "suelo", scale: [30, 4, 1], position: [0, -3.6, -1] });
const pip = scene.create("sprite", { image: "pip_normal", scale: [4.4, 4.0, 1], position: [0.6, -0.9, 0] });
const sombra = scene.create("disc", { scale: [3, 0.5, 1], position: [0, -2.9, -0.5], color: [0.3, 0.2, 0.1], unlit: true, alpha: 0.25 });

// ---------------------------------------------------------------- Estado
const ESTADOS = ["hambre", "limpieza", "energia", "diversion"];
const COLORES = { hambre: [1, 0.6, 0.2], limpieza: [0.3, 0.7, 1], energia: [1, 0.85, 0.2], diversion: [1, 0.4, 0.6] };
const ICONOS = { hambre: "bellota", limpieza: "gota", energia: "luna", diversion: "estrella" };
const NOMBRES = { hambre: "Comida", limpieza: "Limpieza", energia: "Energía", diversion: "Diversión" };
const BAJADA = { hambre: 1.5, limpieza: 1.0, energia: 0.8, diversion: 1.2 };  // puntos por minuto

let est = storage.get("mascota", null) || { hambre: 80, limpieza: 80, energia: 80, diversion: 80, durmiendo: false, t: Date.now() };
// Paso del tiempo mientras el juego estaba cerrado (maximo 1 dia).
{
  const minutos = Math.min((Date.now() - (est.t || Date.now())) / 60000, 24 * 60);
  avanzar(minutos);
}

function limitar(v) { return Math.max(0, Math.min(100, v)); }
function avanzar(minutos) {
  for (const k of ESTADOS) {
    if (k === "energia" && est.durmiendo) est.energia = limitar(est.energia + 6 * minutos);
    else est[k] = limitar(est[k] - BAJADA[k] * minutos);
  }
  if (est.durmiendo && est.energia >= 100) est.durmiendo = false;
}
let guardarEn = 0;
function guardar() { est.t = Date.now(); storage.set("mascota", est); }

// ---------------------------------------------------------------- Acciones
let animFeliz = 0, bocado = null, banio = 0, burbujas = null, juego = null, zetas = [];

function alegrar(seg) { animFeliz = Math.max(animFeliz, seg); }

function comer() {
  if (est.durmiendo || bocado) return;
  bocado = scene.create("sprite", { image: "bellota", scale: 1.2, position: [-5, 3, 0.5] });
  bocado.t = 0;
}

function banar() {
  if (est.durmiendo) return;
  banio = 2.5;
  if (burbujas) burbujas.remove();
  burbujas = particles.emitter({
    position: [0.3, -1.2, 0.5], area: [3.5, 3, 0], rate: 40, shape: "ring", color: [0.8, 0.95, 1],
    size: 0.45, sizeEnd: 0.7, alpha: 0.9, alphaEnd: 0, life: 1.2, speed: 0.8, direction: [0, 1, 0],
    spread: 0.5, flat: true, additive: false,
  });
}

function dormir() {
  est.durmiendo = !est.durmiendo;
  audio.play(est.durmiendo ? "dormir" : "alerta", { volume: 0.6 });
  guardar();
}

function jugar() {
  if (est.durmiendo || juego) return;
  juego = { tiempo: 10, puntos: 0, estrella: null };
  nuevaEstrella();
}
function nuevaEstrella() {
  if (juego.estrella) juego.estrella.destroy();
  juego.estrella = scene.create("sprite", {
    image: "estrella", scale: 1.3, position: [(Math.random() * 2 - 1) * 4, (Math.random() * 2 - 1) * 1.5 + 1.5, 1],
  });
}

function carino() {
  audio.play("beso", { pitch: 0.9 + Math.random() * 0.3 });
  particles.burst({ position: [pip.position.x, 0.5, 1], count: 6, shape: "heart", color: [1, 0.35, 0.5],
                    size: 0.6, sizeEnd: 0.3, speed: 2, direction: [0, 1, 0], spread: 0.4, flat: true,
                    gravity: [0, 1, 0], life: 1.2, additive: false, alphaEnd: 0 });
  est.diversion = limitar(est.diversion + 3);
  alegrar(1.2);
}

// Pantalla (pixeles) -> mundo (unidades de la camara 2D).
function aMundo(px, py) {
  const H = nioro.height, W = nioro.width;
  return [(px - W / 2) / H * 10, -(py - H / 2) / H * 10];
}

// ---------------------------------------------------------------- Bucle
let parpadeo = 3;
nioro.onUpdate((dt) => {
  const t = nioro.time;
  avanzar(dt / 60);
  guardarEn -= dt;
  if (guardarEn <= 0) { guardar(); guardarEn = 5; }

  const W = nioro.width, H = nioro.height, s = Math.min(W / 540, H / 960);
  const zonaBotones = H - 150 * s;

  // Toques sobre la ardilla o las estrellas del minijuego.
  for (const toque of input.newTouches) {
    if (toque.y > zonaBotones) continue;
    const [mx, my] = aMundo(toque.x, toque.y);
    if (juego && juego.estrella) {
      const e = juego.estrella;
      if (Math.hypot(mx - e.position.x, my - e.position.y) < 1.0) {
        juego.puntos++;
        audio.play("moneda", { pitch: 1 + juego.puntos * 0.03 });
        particles.burst({ position: [e.position.x, e.position.y, 1.2], count: 20, shape: "star", color: [1, 0.85, 0.2],
                          size: 0.35, speed: 4, flat: true, life: 0.6 });
        nuevaEstrella();
        continue;
      }
    }
    if (!est.durmiendo && Math.abs(mx - pip.position.x) < 2 && my > -3 && my < 1.2) carino();
  }

  // Animacion: respira, mira, parpadea.
  let cara = "normal";
  parpadeo -= dt;
  if (parpadeo < 0) { cara = "parpadeo"; if (parpadeo < -0.12) parpadeo = 2 + Math.random() * 3; }
  const triste = ESTADOS.some((k) => est[k] < 25);
  if (triste) cara = cara === "parpadeo" ? cara : "triste";
  if (animFeliz > 0) { cara = "feliz"; animFeliz -= dt; }
  if (est.durmiendo) cara = "dormido";
  pip.setImage("pip_" + cara);
  const respira = est.durmiendo ? Math.sin(t * 1.5) * 0.06 : Math.sin(t * 3) * 0.05;
  const salto = animFeliz > 0 ? Math.abs(Math.sin(t * 10)) * 0.3 : 0;
  pip.setScale(4.4 * (1 - respira * 0.5), 4.0 * (1 + respira), 1);
  pip.position.y = -0.9 + respira * 2 + salto;

  // Comida volando hacia la boca.
  if (bocado) {
    bocado.t += dt * 1.6;
    const k = Math.min(1, bocado.t);
    bocado.setPosition(-5 + (pip.position.x - 0.5 + 5) * k, 3 - 3.2 * k + Math.sin(k * Math.PI) * 1.5, 0.5);
    bocado.rotation.z = k * 8;
    if (k >= 1) {
      audio.play("comer");
      particles.burst({ position: [pip.position.x - 0.5, -0.2, 0.8], count: 14, shape: "square", color: [0.55, 0.35, 0.15],
                        size: 0.18, speed: 2.5, gravity: [0, -9, 0], flat: true, life: 0.7, additive: false });
      est.hambre = limitar(est.hambre + 25);
      bocado.destroy(); bocado = null;
      alegrar(1);
    }
  }

  // Bano
  if (banio > 0) {
    banio -= dt;
    est.limpieza = limitar(est.limpieza + 40 * dt);
    if (Math.random() < dt * 4) audio.play("burbuja", { volume: 0.4, pitch: 0.8 + Math.random() * 0.6 });
    if (banio <= 0 && burbujas) { burbujas.stop(); alegrar(1); }
  }

  // Minijuego
  if (juego) {
    juego.tiempo -= dt;
    if (juego.estrella) juego.estrella.rotation.z = Math.sin(t * 5) * 0.3;
    if (juego.tiempo <= 0) {
      if (juego.estrella) juego.estrella.destroy();
      est.diversion = limitar(est.diversion + juego.puntos * 6);
      audio.play(juego.puntos >= 5 ? "ganar" : "pop");
      alegrar(1.5);
      juego = null;
    }
  }

  // Noche: la habitacion se oscurece.
  const oscuro = est.durmiendo ? 0.45 : 1;
  pared.setColor(oscuro, oscuro, oscuro + (1 - oscuro) * 0.3);
  suelo.setColor(oscuro, oscuro, oscuro);
  pip.setColor(oscuro + 0.15, oscuro + 0.15, oscuro + 0.25);
  if (est.durmiendo && Math.random() < dt * 1.2) zetas.push({ x: W * 0.62, y: H * 0.42, v: 0 });

  // ---------------------------------------------------------------- Interfaz
  // Barras de necesidades
  const anchoBarra = (W - 60 * s) / 2;
  ESTADOS.forEach((k, i) => {
    const x = 20 * s + (i % 2) * (anchoBarra + 20 * s), y = 20 * s + Math.floor(i / 2) * 70 * s;
    ui.rect(x, y, anchoBarra, 56 * s, [0, 0, 0, 0.25]);
    ui.image(ICONOS[k], x + 8 * s, y + 8 * s, 40 * s, 40 * s);
    ui.text(NOMBRES[k], x + 56 * s, y + 9 * s, { size: 13 * s, color: [1, 1, 1] });
    const c = COLORES[k], v = est[k] / 100;
    ui.rect(x + 56 * s, y + 30 * s, anchoBarra - 66 * s, 14 * s, [1, 1, 1, 0.3]);
    ui.rect(x + 56 * s, y + 30 * s, (anchoBarra - 66 * s) * v, 14 * s, v < 0.25 ? [1, 0.2, 0.2] : c);
  });

  // Estado de animo
  let mensaje = "¡Hola! Tócame";
  if (est.durmiendo) mensaje = "Zzz... (toca Dormir para despertarla)";
  else if (juego) mensaje = "¡Atrapa las estrellas! " + Math.ceil(juego.tiempo) + " s  •  " + juego.puntos;
  else if (est.hambre < 25) mensaje = "Tengo hambre...";
  else if (est.limpieza < 25) mensaje = "Necesito un baño";
  else if (est.energia < 25) mensaje = "Tengo sueño...";
  else if (est.diversion < 25) mensaje = "¿Jugamos?";
  else if (animFeliz > 0) mensaje = "¡Qué feliz estoy!";
  ui.text(mensaje, W / 2, 170 * s, { size: 20 * s, align: "center", color: [0.25, 0.15, 0.08] });

  // Zetas al dormir
  for (let i = zetas.length - 1; i >= 0; --i) {
    const z = zetas[i];
    z.v += dt;
    ui.text("Z", z.x + Math.sin(z.v * 3) * 15 * s + z.v * 30 * s, z.y - z.v * 70 * s, (16 + z.v * 14) * s,
            { color: [1, 1, 1, Math.max(0, 1 - z.v / 2)] });
    if (z.v > 2) zetas.splice(i, 1);
  }

  // Botones
  const bw = (W - 50 * s) / 4, by = H - 130 * s, bh = 110 * s;
  const botones = [["Comer", "bellota", comer], ["Bañar", "gota", banar], [est.durmiendo ? "Despertar" : "Dormir", "luna", dormir], ["Jugar", "estrella", jugar]];
  botones.forEach(([texto, icono, accion], i) => {
    const x = 10 * s + i * (bw + 10 * s);
    const pulsado = ui.button("", x, by, bw, bh, { background: [0.35, 0.22, 0.12, 0.85] });
    ui.image(icono, x + bw / 2 - 26 * s, by + 12 * s, 52 * s, 52 * s);
    ui.text(texto, x + bw / 2, by + 76 * s, { size: 15 * s, align: "center" });
    if (pulsado) { audio.play("click"); accion(); }
  });
});
