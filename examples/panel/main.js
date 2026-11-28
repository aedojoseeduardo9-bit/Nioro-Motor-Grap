// Panel: un escritorio de widgets como Nioro Box (el panel de Nioro Launcher),
// hecho solo con la Interfaz de la biblioteca (estilo + biblioteca.dibujar).
// - Toca los botones de los widgets (música, contador, temporizador, lista).
// - Desliza a los lados (o toca los puntos) para cambiar de página.
// - Arriba a la derecha: cambia el tema y el color.

scene.environment.background([0, 0, 0]);

let tema = 0, acento = 0, pagina = 0, paginaV = 0, arrastre = null;
let contador = 3, sonando = true, cancion = 0, progreso = 0.3;
let restante = 0, total = 0;
const CANCIONES = [["Midnight Circuit", "Neon Harbor"], ["Luz de invierno", "Los Cometas"], ["Pixel Sunrise", "Nioro Band"]];
const TAREAS = ["Beber agua", "Estirarse", "Terminar el nivel 2"];
const hechas = [true, false, false];

// Páginas: [widget, columna, fila, ancho, alto] en una rejilla de 4×2 (horizontal) o 2×4 (vertical)
const PAGINAS = {
  horizontal: [
    [["Reloj", 0, 0, 2, 1], ["Calendario", 2, 0, 1, 2], ["Tiempo", 3, 0, 1, 1], ["Música", 0, 1, 2, 1], ["Contador", 3, 1, 1, 1]],
    [["Reloj en palabras", 0, 0, 2, 1], ["Progreso", 2, 0, 1, 1], ["Batería", 3, 0, 1, 1], ["Temporizador", 0, 1, 2, 1], ["Lista", 2, 1, 2, 1]],
  ],
  vertical: [
    [["Reloj", 0, 0, 2, 1], ["Tiempo", 0, 1, 2, 1], ["Música", 0, 2, 2, 1], ["Calendario", 0, 3, 1, 1], ["Contador", 1, 3, 1, 1]],
    [["Reloj en palabras", 0, 0, 2, 1], ["Temporizador", 0, 1, 2, 1], ["Lista", 0, 2, 2, 1], ["Progreso", 0, 3, 1, 1], ["Batería", 1, 3, 1, 1]],
  ],
};

const minSeg = (t) => Math.floor(t / 60) + ":" + String(Math.floor(t % 60)).padStart(2, "0");

function datos(widget) {
  switch (widget) {
    case "Música": return { titulo: CANCIONES[cancion][0], artista: CANCIONES[cancion][1], progreso, sonando };
    case "Contador": return { valor: contador };
    case "Temporizador": return { valor: total ? restante / total : 0, texto: minSeg(restante) };
    case "Lista": return { items: TAREAS, hechos: hechas };
    case "Batería": return { valor: 0.82, estado: "Cargando · 25 °C" };
    default: return {};
  }
}

// lo que se tocó dentro de un widget
function tocar(widget, que) {
  if (que === null || arrastre && arrastre.movido) return;
  if (widget === "Música") {
    if (que === "reproducir") sonando = !sonando;
    else { cancion = (cancion + (que === "siguiente" ? 1 : CANCIONES.length - 1)) % CANCIONES.length; progreso = 0; }
  } else if (widget === "Contador") contador += que === "mas" ? 1 : -1;
  else if (widget === "Temporizador") { total = restante = parseInt(que, 10) * 60; }
  else if (widget === "Lista") hechas[que] = !hechas[que];
  audio.play("click", { volume: 0.3 });
}

nioro.onUpdate((dt) => {
  const W = nioro.width, H = nioro.height;
  const s = estilo.escala();
  estilo.usar({ tema, acento });
  estilo.fondo();

  if (sonando) progreso = (progreso + dt / 180) % 1;
  if (restante > 0) {
    restante = Math.max(0, restante - dt);
    if (restante === 0) audio.play("moneda");
  }

  // deslizar entre páginas
  const p = input.pointer;
  if (p.down && !arrastre) arrastre = { x: p.x, dx: 0, movido: false };
  if (arrastre) {
    if (p.down) {
      arrastre.dx = p.x - arrastre.x;
      if (Math.abs(arrastre.dx) > 12 * s) arrastre.movido = true;
    } else {
      if (arrastre.dx < -W * 0.15) pagina = Math.min(1, pagina + 1);
      if (arrastre.dx > W * 0.15) pagina = Math.max(0, pagina - 1);
      arrastre = null;
    }
  }
  paginaV += (pagina - paginaV) * Math.min(1, dt * 12);
  const desplazado = paginaV - (arrastre && arrastre.movido ? arrastre.dx / W : 0);

  // barra de arriba: título, tema y color
  const m = 16 * s, arriba = 58 * s, abajo = 34 * s;
  estilo.titulo("Nioro Panel", m, 22 * s, estilo.acento, { size: 13 });
  if (estilo.boton(estilo.temas[tema], W - m - 44 * s - 150 * s, 13 * s, 150 * s, 34 * s, { size: 13 })) tema = (tema + 1) % estilo.temas.length;
  ui.circle(W - m - 17 * s, 30 * s, 17 * s, estilo.acento);
  ui.roundRect(W - m - 34 * s, 13 * s, 34 * s, 34 * s, 17 * s, [1, 1, 1, 0.35], { border: 2 * s });
  if (estilo.tocado(W - m - 40 * s, 8 * s, 44 * s, 44 * s)) acento = (acento + 1) % estilo.acentos.length;

  // widgets de las páginas visibles
  const horizontal = W > H;
  const cols = horizontal ? 4 : 2, filas = horizontal ? 2 : 4;
  const cw = (W - m * (cols + 1)) / cols, ch = (H - arriba - abajo - m * (filas - 1)) / filas;
  PAGINAS[horizontal ? "horizontal" : "vertical"].forEach((widgets, i) => {
    const ox = (i - desplazado) * W;
    if (Math.abs(ox) >= W) return;
    for (const [w, c, f, sc, sf] of widgets) {
      const x = ox + m + c * (cw + m), y = arriba + f * (ch + m);
      const nombre = w + "/" + estilo.temas[tema] + "/Original/" + estilo.acentos[acento];
      tocar(w, biblioteca.dibujar(nombre, x, y, cw * sc + m * (sc - 1), ch * sf + m * (sf - 1), datos(w)));
    }
  });

  // puntos de página (se pueden tocar)
  estilo.puntos(2, paginaV, W / 2, H - abajo / 2);
  if (estilo.tocado(W / 2 - 40 * s, H - abajo, 40 * s, abajo)) pagina = 0;
  if (estilo.tocado(W / 2, H - abajo, 40 * s, abajo)) pagina = 1;
});
