// =============================================================================
// Nioro Motor Grap - animaciones de la aplicacion.
// Transiciones entre pantallas, entradas escalonadas, botones con resorte,
// rectangulos redondeados, cargando, titulo ondulado, confeti y fondo vivo.
// =============================================================================

const A = anim;
let pantallaT = 0;          // momento del ultimo cambio de pantalla
let pantallaAnterior = "";

// Cambia de pantalla con transicion animada.
function irA(p) {
  if (p === pantalla) return;
  pantallaAnterior = pantalla;
  pantalla = p;
  pantallaT = nioro.time;
  audio.play("cambio", { volume: 0.25, pitch: 1.4 });
}

// Entrada escalonada del elemento i: devuelve { dx, dy, a, k } para deslizar y aparecer.
function entrada(i, desde) {
  const t0 = desde === undefined ? pantallaT : desde;
  const p = A.progress(t0, 0.45, 0.05 + i * 0.045);
  const k = A.ease.outBack(p);
  return { dx: (1 - k) * -70 * s, dy: (1 - k) * 18 * s, a: Math.min(1, p * 1.6), k };
}

// Rectangulo con esquinas redondeadas.
function rrect(x, y, w, h, r, color) {
  r = Math.max(0, Math.min(r, w / 2, h / 2));
  if (r < 1) { ui.rect(x, y, w, h, color); return; }
  ui.rect(x + r, y, w - 2 * r, h, color);
  ui.rect(x, y + r, r, h - 2 * r, color);
  ui.rect(x + w - r, y + r, r, h - 2 * r, color);
  for (const [cx, cy] of [[x + r, y + r], [x + w - r, y + r], [x + r, y + h - r], [x + w - r, y + h - r]]) ui.circle(cx, cy, r, color);
}

const conAlfa = (c, a) => [c[0], c[1], c[2], (c[3] === undefined ? 1 : c[3]) * a];
const aclarar = (c, k) => [c[0] + (1 - c[0]) * k, c[1] + (1 - c[1]) * k, c[2] + (1 - c[2]) * k, c[3] === undefined ? 1 : c[3]];

// Puntos que giran (cargando...).
function cargando(cx, cy, r, color) {
  for (let i = 0; i < 8; ++i) {
    const a = nioro.time * 6 + i * Math.PI / 4;
    const f = ((i + Math.floor(nioro.time * 8)) % 8) / 8;
    ui.circle(cx + Math.cos(a) * r, cy + Math.sin(a) * r, r * (0.12 + 0.12 * f), conAlfa(color || COL.acento, 0.3 + 0.7 * f));
  }
}

// Titulo con letras que ondulan y un brillo que lo recorre.
function tituloOndulado(texto, x, y, size, color) {
  const cw = size * 6 / 7;
  const letras = Array.from(texto);
  const brillo = (nioro.time * 0.6) % 1.6 - 0.3;
  letras.forEach((ch, i) => {
    const t = i / Math.max(1, letras.length - 1);
    const dy = Math.sin(nioro.time * 3 + i * 0.45) * size * 0.08;
    const luz = Math.max(0, 1 - Math.abs(t - brillo) * 6);
    const ent = A.ease.outBack(A.progress(0, 0.6, i * 0.04));
    ui.text(ch, x + i * cw, y + dy + (1 - ent) * -size, { size, color: conAlfa(aclarar(color, luz * 0.7), Math.min(1, ent * 2)), shadow: true });
  });
}

// Confeti en una posicion de la pantalla (pixeles).
function confeti(px, py) {
  const wx = (px - W / 2) / H * 10, wy = -(py - H / 2) / H * 10;
  for (const c of [[1, 0.6, 0.2], [0.35, 0.85, 0.5], [0.35, 0.6, 1], [1, 0.35, 0.55], [1, 0.9, 0.3]])
    particles.burst({ position: [wx, wy, 1], count: 14, color: c, size: 0.16, sizeEnd: 0.05, speed: 5, speedRandom: 0.6,
                      flat: true, shape: Math.random() < 0.5 ? "star" : "square", spin: 8, gravity: [0, -9, 0], life: 1.3,
                      additive: false, alpha: 1, alphaEnd: 0 });
}

// Fondo vivo: luces suaves que suben (solo en la camara 2D).
particles.emitter({
  position: [0, -6.5, -1], area: [22, 0, 0], rate: 14, color: [1, 0.55, 0.2], colorEnd: [0.55, 0.35, 1],
  size: 0.22, sizeEnd: 0, alpha: 0.35, alphaEnd: 0, speed: 0.8, speedRandom: 0.6, direction: [0, 1, 0], spread: 0.25,
  life: 9, flat: true,
});

// Transicion encima de todo: barrido de color + fundido.
function dibujarTransicion() {
  const p = A.progress(pantallaT, 0.42);
  if (p >= 1) return;
  const k = A.ease.inOutCubic(p);
  ui.rect(0, 0, W, H, conAlfa(COL.fondo, (1 - k) * 0.85));
  const x = -W * 0.3 + k * W * 1.6;
  ui.rect(x, 0, W * 0.08, H, conAlfa(COL.acento, 0.35 * (1 - p)));
  ui.rect(x - W * 0.12, 0, W * 0.04, H, conAlfa(COL.acento, 0.15 * (1 - p)));
}
