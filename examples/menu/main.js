// Nioro Juegos: menu que reune todos los juegos en una sola app.
// Al empaquetar, tools/nioro.py copia los juegos de nioro.json en la carpeta "juegos/".
// Para volver al menu desde un juego: Esc (PC) o el boton Atras (Android).

const JUEGOS = [
  { id: "pelota-colores", nombre: "Pelota de Colores", texto: "Toca para saltar y cruza tu color", color: [0.95, 0.3, 0.45], icono: "i_pelota" },
  { id: "mascota", nombre: "Mascota", texto: "Cuida a la ardilla", color: [0.85, 0.55, 0.25], icono: "i_ardilla" },
  { id: "aventura-3d", nombre: "Aventura 3D", texto: "Islas flotantes y estrellas", color: [0.35, 0.55, 0.95], icono: "i_estrella" },
  { id: "juego-esquiva", nombre: "Esquiva", texto: "Esquiva los bloques de neón", color: [0.6, 0.35, 0.9], icono: "i_bloque" },
  { id: "materiales", nombre: "Materiales", texto: "64.000 materiales PBR", color: [0.3, 0.75, 0.6], icono: "i_esfera" },
  { id: "hola-cubo", nombre: "Hola Cubo", texto: "El ejemplo más simple", color: [0.9, 0.75, 0.25], icono: "i_cubo" },
];

// Iconos en pixel art (creados aqui mismo).
images.draw("i_pelota", ["..rrrr..", ".rrrrrr.", "rrwrrrrr", "rrrrrrrr", "yyyyyyyy", "yyyyyyyy", ".yyyyyy.", "..yyyy.."],
            { r: "#ff4d6d", y: "#ffd23f", w: "#ffffff" });
images.draw("i_ardilla", [".o..o..tt.", "obbobo.ttt", "obbbbo.ttt", "owbwbo.tt.", "obbbbo.t..", ".obbo.t...", "obllbot...", ".obbo....."],
            { o: "#3b2314", b: "#c47a3a", t: "#a8622c", w: "#ffffff", l: "#f2d3a0" });
images.draw("i_estrella", ["...a...", "...a...", "aaaaaaa", ".aaaaa.", "..aaa..", ".aa.aa.", ".a...a."], { a: "#ffd23f" });
images.draw("i_bloque", ["aaaaaa", "abbbba", "abbbba", "abbbba", "abbbba", "aaaaaa"], { a: "#b44dff", b: "#e0a8ff" });
images.draw("i_esfera", ["..aaaa..", ".abbaaa.", "abbaaaaa", "aaaaaaaa", "aaaaaaac", "aaaaaacc", ".aaaacc.", "..cccc.."],
            { a: "#3fbf9f", b: "#c8fff0", c: "#1f6f5f" });
images.draw("i_cubo", ["..aaaa..", ".aaaaaa.", "bbbbcccc", "bbbbcccc", "bbbbcccc", "bbbbcccc", ".bbbccc.", "..bbcc.."],
            { a: "#ffe680", b: "#e0b030", c: "#a87a10" });

// Fondo animado: puntos de luz que suben.
scene.camera.set2D(0, 0, 10);
scene.environment.background([0.07, 0.06, 0.13]);
particles.emitter({ position: [0, -6, 0], area: [18, 0, 0], rate: 25, color: [0.6, 0.5, 1], colorEnd: [1, 0.4, 0.7],
                    size: 0.18, sizeEnd: 0, speed: 1.2, direction: [0, 1, 0], spread: 0.2, life: 6, flat: true });

// Tamano de letra que hace caber el texto en "ancho" pixeles.
const ajustar = (texto, size, ancho) => Math.min(size, size * ancho / Math.max(1, ui.textWidth(texto, size)));
const ruta = (id) => (nioro.exists("juegos/" + id + "/main.js") ? "juegos/" + id : "../" + id);
let abriendo = null;

nioro.onUpdate((dt) => {
  const W = nioro.width, H = nioro.height;
  const s = Math.min(W / 540, H / 960, W / 900 * 1.3);
  const horizontal = W > H;

  ui.text("NIORO JUEGOS", W / 2, 40 * s, { size: 46 * s, align: "center", shadow: true, color: [1, 0.85, 0.35] });
  ui.text("Hecho con Nioro Motor Grap", W / 2, 105 * s, { size: 16 * s, align: "center", color: [1, 1, 1, 0.6] });

  const cols = horizontal ? 3 : 1;
  const margen = 20 * s, top = 150 * s;
  const cw = (W - margen * (cols + 1)) / cols;
  const ch = horizontal ? Math.min(150 * s, (H - top - 60 * s) / 2 - margen) : Math.min(120 * s, (H - top - 70 * s) / JUEGOS.length - margen * 0.6);
  JUEGOS.forEach((j, i) => {
    const col = i % cols, fila = Math.floor(i / cols);
    const x = margen + col * (cw + margen), y = top + fila * (ch + (horizontal ? margen : margen * 0.6));
    const c = j.color;
    const pulsado = ui.button("", x, y, cw, ch, { background: [c[0] * 0.35, c[1] * 0.35, c[2] * 0.35, 0.9] });
    ui.rect(x, y, 8 * s, ch, [c[0], c[1], c[2], 1]);
    const tamIcono = ch * 0.6;
    ui.image(j.icono, x + 26 * s, y + (ch - tamIcono) / 2, tamIcono, tamIcono);
    const tx = x + 40 * s + tamIcono, libre = x + cw - tx - 12 * s;
    ui.text(j.nombre, tx, y + ch * 0.28, { size: ajustar(j.nombre, Math.min(26 * s, ch * 0.22), libre), color: [1, 1, 1], shadow: true });
    ui.text(j.texto, tx, y + ch * 0.6, { size: ajustar(j.texto, Math.min(15 * s, ch * 0.13), libre), color: [1, 1, 1, 0.7] });
    if (pulsado && !abriendo) {
      audio.play("click");
      abriendo = { id: j.id, t: 0.25 };
    }
  });

  const ayuda = nioro.platform === "android" ? "Para volver al menú: botón Atrás" : "Volver al menú: Esc  •  Pantalla completa: F11";
  ui.text(ayuda, W / 2, H - 40 * s, { size: ajustar(ayuda, 14 * s, W - 40 * s), align: "center", color: [1, 1, 1, 0.5] });

  // Pequena transicion antes de abrir el juego.
  if (abriendo) {
    abriendo.t -= dt;
    ui.rect(0, 0, W, H, [0, 0, 0, Math.min(1, 1 - abriendo.t / 0.25)]);
    if (abriendo.t <= 0) { nioro.loadGame(ruta(abriendo.id)); abriendo = null; }
  }
});
