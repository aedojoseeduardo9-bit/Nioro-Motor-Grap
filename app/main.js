// =============================================================================
// Nioro Motor Grap - la aplicacion del motor.
// Proyectos, editor de codigo, biblioteca, ayuda, jugar y exportar.
// Esta hecha con el propio motor (JavaScript sobre el nucleo en C++).
// =============================================================================

const ANDROID = nioro.platform === "android";
const VERSION = "0.7";
const COL = {
  fondo: [0.07, 0.07, 0.1], panel: [0.12, 0.12, 0.17], panel2: [0.17, 0.17, 0.24], borde: [0.25, 0.25, 0.34],
  acento: [1, 0.6, 0.2], texto: [0.93, 0.93, 0.96], tenue: [0.58, 0.6, 0.7], rojo: [0.92, 0.27, 0.32],
  verde: [0.35, 0.85, 0.5], azul: [0.35, 0.6, 1],
};
const SINTAXIS = {
  clave: [0.98, 0.45, 0.62], cadena: [0.62, 0.9, 0.5], numero: [0.98, 0.76, 0.42], comentario: [0.47, 0.52, 0.62],
  api: [0.45, 0.76, 1], funcion: [0.9, 0.84, 0.5], texto: [0.9, 0.9, 0.94],
};
const PALABRAS = new Set(("const let var function return if else for while do break continue new class extends " +
  "this true false null undefined of in typeof instanceof switch case default try catch finally throw async await " +
  "import export static get set").split(" "));
const APIS = new Set(("nioro scene materials input ui storage audio particles physics images files system Math " +
  "console JSON Date Array Object String Number anim net").split(" "));

scene.camera.set2D(0, 0, 10);
scene.environment.background(COL.fondo);
nioro.include("animacion.js");

// ---------------------------------------------------------------- Plantillas
const VACIO_3D = `// Mi juego 3D - creado con Nioro Motor Grap
scene.camera.set([0, 3, 7], [0, 0.5, 0], 55);
scene.light.set([-0.5, -1, -0.4], [1, 0.96, 0.9], 3);

scene.create("plane", { scale: [20, 1, 20], material: "Baldosa/Gris/Grande" });
const cubo = scene.create("cube", { position: [0, 1, 0], material: "Metal/Oro/Pulido" });

nioro.onUpdate((dt) => {
  cubo.rotation.y += dt;
  if (input.tapped) audio.play("salto");
  ui.text("¡Hola!", 20, 20, { size: 28, shadow: true });
});
`;
const VACIO_2D = `// Mi juego 2D - creado con Nioro Motor Grap
scene.camera.set2D(0, 0, 10);
scene.environment.background([0.1, 0.1, 0.18]);

const pelota = scene.create("disc", { scale: 1, material: "Neón/Azul", unlit: true });
let vy = 0;

nioro.onUpdate((dt) => {
  if (input.tapped) { vy = 8; audio.play("salto"); }
  vy -= 20 * dt;
  pelota.position.y = Math.max(-4, pelota.position.y + vy * dt);
  ui.text("Toca para saltar", nioro.width / 2, 30, { size: 24, align: "center" });
});
`;
const PLANTILLAS = [
  { id: "vacio3d", nombre: "Vacío 3D", texto: "Escena 3D con un cubo", codigo: VACIO_3D, color: [0.9, 0.75, 0.25] },
  { id: "vacio2d", nombre: "Vacío 2D", texto: "Cámara 2D y una pelota", codigo: VACIO_2D, color: [0.35, 0.6, 1] },
  { id: "pelota-colores", nombre: "Pelota de Colores", texto: "2D: toca y cruza tu color", color: [0.95, 0.3, 0.45] },
  { id: "mascota", nombre: "Mascota", texto: "Mascota virtual en pixel art", color: [0.85, 0.55, 0.25] },
  { id: "aventura-3d", nombre: "Aventura 3D", texto: "Islas, física y joystick", color: [0.4, 0.55, 0.95] },
  { id: "juego-esquiva", nombre: "Esquiva", texto: "Arcade 3D de neón", color: [0.6, 0.35, 0.9] },
  { id: "materiales", nombre: "Galería de materiales", texto: "Prueba materiales PBR", color: [0.3, 0.75, 0.6] },
];
function codigoPlantilla(p) {
  if (p.codigo) return p.codigo;
  return nioro.readText("juegos/" + p.id + "/main.js") || nioro.readText("../examples/" + p.id + "/main.js") || VACIO_3D;
}

// ---------------------------------------------------------------- Utilidades
let W = 1280, H = 720, s = 1;
const nombreDe = (ruta) => ruta.split(/[\\/]/).filter(Boolean).pop() || ruta;
const limpiarNombre = (t) => t.replace(/[<>:"/\\|?*]/g, "").trim() || "Mi juego";
const anchoTexto = (t, size) => ui.textWidth(t, size);
const ajustar = (t, size, ancho) => Math.min(size, size * ancho / Math.max(1, anchoTexto(t, size)));
const dentro = (p, x, y, w, h) => p.x >= x && p.x <= x + w && p.y >= y && p.y <= y + h;

let avisoTexto = "", avisoColor = COL.verde, avisoT = 0;
function aviso(t, color) { avisoTexto = t; avisoColor = color || COL.verde; avisoT = 3; }

// Boton animado: crece al pasar el raton, se hunde al pulsar y rebota al soltar.
function boton(texto, x, y, w, h, o) {
  o = o || {};
  const id = "b:" + (o.id || texto + "@" + Math.round(y / 8));
  const p = input.pointer;
  const encima = !ANDROID && dentro(p, x, y, w, h);
  const pulsado = p.down && dentro(p, x, y, w, h);
  const esc = A.spring(id, pulsado ? 0.92 : encima ? 1.04 : 1, { stiffness: 420, damping: 16 });
  const luz = A.approach(id + "l", encima || pulsado ? 1 : 0, 12);
  const r = ui.button("", x, y, w, h, { background: [0, 0, 0, 0] });
  const fondo = o.fondo || COL.panel2, alfa = o.alfa === undefined ? 1 : o.alfa;
  const ew = w * esc, eh = h * esc, ex = x + (w - ew) / 2, ey = y + (h - eh) / 2;
  if (luz > 0.01) rrect(ex - 3 * s, ey - 3 * s, ew + 6 * s, eh + 6 * s, Math.min(10 * s, eh / 2) + 3 * s, conAlfa(fondo, 0.25 * luz * alfa));
  rrect(ex, ey, ew, eh, Math.min(8 * s, eh / 2), conAlfa(aclarar(fondo, 0.12 * luz), alfa));
  const size = ajustar(texto, (o.size || Math.min(h * 0.38, 18 * s)) * esc, ew - 12 * s);
  ui.text(texto, x + w / 2, ey + (eh - size) / 2, { size, align: "center", color: o.color || COL.texto });
  if (r) audio.play("click", { volume: 0.25 });
  return r;
}

// ---------------------------------------------------------------- Estado
let pantalla = "proyectos";
let proyecto = null;   // { dir, nombre }
let archivos = [];
let doc = null;
let foco = null;       // "codigo" | "nombre" | "buscar"
let errorJuego = "", errorLinea = -1;
let tamCodigo = storage.get("tamCodigo", ANDROID ? 15 : 13);
let mostrarTecladoPC = false;

function guardarEstado() {
  storage.set("editor", {
    pantalla: pantalla === "proyectos" ? "proyectos" : "editor",
    proyecto: proyecto ? proyecto.dir : null,
    archivo: doc ? doc.archivo : "main.js",
    cx: doc ? doc.cx : 0, cy: doc ? doc.cy : 0, scroll: doc ? doc.scroll : 0,
  });
}

// ---------------------------------------------------------------- Proyectos
const raiz = () => files.projectsDir;
function listarProyectos() {
  return files.list(raiz()).filter((e) => e.dir && files.exists(raiz() + "/" + e.name + "/main.js")).map((e) => e.name);
}
function crearProyecto(nombre, plantilla) {
  const base = limpiarNombre(nombre);
  let dir = raiz() + "/" + base, k = 2;
  while (files.exists(dir)) dir = raiz() + "/" + base + " " + k++;
  files.mkdir(dir);
  files.write(dir + "/main.js", codigoPlantilla(plantilla));
  files.write(dir + "/nioro.json", JSON.stringify({ name: nombreDe(dir), version: "1.0" }, null, 2) + "\n");
  abrirProyecto(dir);
  aviso("Proyecto creado: " + nombreDe(dir));
}
function abrirProyecto(dir) {
  proyecto = { dir, nombre: nombreDe(dir) };
  listarArchivos();
  abrirArchivo("main.js");
  irA("editor");
  foco = "codigo";
}
function listarArchivos() {
  archivos = files.list(proyecto.dir).filter((e) => !e.dir && /\.(js|json|txt|md)$/i.test(e.name)).map((e) => e.name);
  archivos.sort((a, b) => (a === "main.js" ? -1 : b === "main.js" ? 1 : a.localeCompare(b)));
}

// ---------------------------------------------------------------- Documento
function abrirArchivo(nombre) {
  if (doc && doc.sucio) guardar();
  const t = files.read(proyecto.dir + "/" + nombre);
  doc = {
    archivo: nombre, lineas: (t === null ? "" : t).replace(/\r/g, "").split("\n"),
    cx: 0, cy: 0, ax: null, ay: null, scroll: 0, scrollX: 0, deshacer: [], rehacer: [], sucio: false, ultimo: "",
  };
}
function guardar() {
  if (!doc || !proyecto) return;
  if (files.write(proyecto.dir + "/" + doc.archivo, doc.lineas.join("\n"))) {
    doc.sucio = false;
  } else aviso("No se pudo guardar", COL.rojo);
}
function nuevoArchivo() {
  let n = 2;
  while (archivos.includes("archivo" + n + ".js")) n++;
  const nombre = "archivo" + n + ".js";
  files.write(proyecto.dir + "/" + nombre, "// Cárgalo desde main.js con: nioro.include(\"" + nombre + "\");\n");
  listarArchivos();
  abrirArchivo(nombre);
}

// --- Edicion ---
function foto(tipo) {
  if (tipo === "char" && doc.ultimo === "char") return;
  doc.deshacer.push({ t: doc.lineas.join("\n"), cx: doc.cx, cy: doc.cy });
  if (doc.deshacer.length > 300) doc.deshacer.shift();
  doc.rehacer = [];
  doc.ultimo = tipo;
}
function restaurar(desde, hacia) {
  const f = desde.pop();
  if (!f) return;
  hacia.push({ t: doc.lineas.join("\n"), cx: doc.cx, cy: doc.cy });
  doc.lineas = f.t.split("\n");
  doc.cy = Math.min(f.cy, doc.lineas.length - 1);
  doc.cx = Math.min(f.cx, doc.lineas[doc.cy].length);
  doc.ax = null; doc.sucio = true; doc.ultimo = "";
}
function seleccion() {
  if (doc.ax === null) return null;
  if (doc.ax === doc.cx && doc.ay === doc.cy) return null;
  const a = [doc.ay, doc.ax], b = [doc.cy, doc.cx];
  return a[0] < b[0] || (a[0] === b[0] && a[1] < b[1]) ? [a[0], a[1], b[0], b[1]] : [b[0], b[1], a[0], a[1]];
}
function textoSeleccion() {
  const r = seleccion();
  if (!r) return "";
  const [y1, x1, y2, x2] = r;
  if (y1 === y2) return doc.lineas[y1].slice(x1, x2);
  const partes = [doc.lineas[y1].slice(x1)];
  for (let y = y1 + 1; y < y2; ++y) partes.push(doc.lineas[y]);
  partes.push(doc.lineas[y2].slice(0, x2));
  return partes.join("\n");
}
function borrarSeleccion() {
  const r = seleccion();
  doc.ax = null;
  if (!r) return false;
  const [y1, x1, y2, x2] = r;
  doc.lineas.splice(y1, y2 - y1 + 1, doc.lineas[y1].slice(0, x1) + doc.lineas[y2].slice(x2));
  doc.cy = y1; doc.cx = x1;
  return true;
}
function insertar(texto) {
  borrarSeleccion();
  const partes = texto.replace(/\r/g, "").replace(/\t/g, "  ").split("\n");
  const linea = doc.lineas[doc.cy];
  const antes = linea.slice(0, doc.cx), despues = linea.slice(doc.cx);
  if (partes.length === 1) {
    doc.lineas[doc.cy] = antes + partes[0] + despues;
    doc.cx += partes[0].length;
  } else {
    const nuevas = [antes + partes[0], ...partes.slice(1, -1), partes[partes.length - 1] + despues];
    doc.lineas.splice(doc.cy, 1, ...nuevas);
    doc.cy += partes.length - 1;
    doc.cx = partes[partes.length - 1].length;
  }
  doc.sucio = true;
}
function nuevaLinea() {
  const linea = doc.lineas[doc.cy];
  let sangria = (linea.match(/^\s*/) || [""])[0];
  const antes = linea.slice(0, doc.cx).trimEnd();
  if (/[{[(]$/.test(antes)) sangria += "  ";
  insertar("\n" + sangria);
  // Si se pulso Enter entre { y }, deja la llave cerrada en su propia linea.
  const resto = doc.lineas[doc.cy].slice(doc.cx);
  if (/^[}\])]/.test(resto) && /[{[(]$/.test(antes)) {
    const cx = doc.cx;
    insertar("\n" + sangria.slice(2));
    doc.cy -= 1; doc.cx = cx;
  }
}
function moverCursor(dx, dy, extender) {
  if (extender && doc.ax === null) { doc.ax = doc.cx; doc.ay = doc.cy; }
  if (!extender) {
    const r = seleccion();
    doc.ax = null;
    if (r && (dx || dy)) {
      if (dx < 0 || dy < 0) { doc.cy = r[0]; doc.cx = r[1]; } else { doc.cy = r[2]; doc.cx = r[3]; }
      if (dx) return;
    }
  }
  if (dx < 0) {
    if (doc.cx > 0) doc.cx--; else if (doc.cy > 0) { doc.cy--; doc.cx = doc.lineas[doc.cy].length; }
  } else if (dx > 0) {
    if (doc.cx < doc.lineas[doc.cy].length) doc.cx++; else if (doc.cy < doc.lineas.length - 1) { doc.cy++; doc.cx = 0; }
  }
  if (dy) {
    doc.cy = Math.max(0, Math.min(doc.lineas.length - 1, doc.cy + dy));
    doc.cx = Math.min(doc.cx, doc.lineas[doc.cy].length);
  }
}
function teclaCodigo(ev) {
  const ctrl = input.key("Ctrl"), shift = input.key("Shift");
  doc.seguir = true;
  if (ev.char !== undefined) {
    if (ctrl) return;
    foto("char");
    insertar(ev.char);
    return;
  }
  const k = ev.key;
  if (ctrl) {
    if (k === "S") { guardar(); aviso("Guardado"); }
    else if (k === "Z") restaurar(doc.deshacer, doc.rehacer);
    else if (k === "Y") restaurar(doc.rehacer, doc.deshacer);
    else if (k === "A") { doc.ay = 0; doc.ax = 0; doc.cy = doc.lineas.length - 1; doc.cx = doc.lineas[doc.cy].length; }
    else if (k === "C" || k === "X") {
      const t = textoSeleccion() || doc.lineas[doc.cy] + "\n";
      portapapeles(t);
      if (k === "X") {
        foto("cortar");
        if (!borrarSeleccion()) { doc.lineas.splice(doc.cy, 1); if (!doc.lineas.length) doc.lineas = [""]; doc.cy = Math.min(doc.cy, doc.lineas.length - 1); doc.cx = 0; }
        doc.sucio = true;
      }
    } else if (k === "V") { foto("pegar"); insertar(portapapeles()); }
    else if (k === "D") { foto("dup"); doc.lineas.splice(doc.cy, 0, doc.lineas[doc.cy]); doc.cy++; doc.sucio = true; }
    else if (k === "R") jugar();
    else if (k === "ArrowLeft" || k === "ArrowRight") {
      // Saltar palabra
      const dir = k === "ArrowLeft" ? -1 : 1;
      do moverCursor(dir, 0, shift); while (/\w/.test(doc.lineas[doc.cy][doc.cx - (dir < 0 ? 1 : 0)] || ""));
    }
    return;
  }
  switch (k) {
    case "ArrowLeft": moverCursor(-1, 0, shift); break;
    case "ArrowRight": moverCursor(1, 0, shift); break;
    case "ArrowUp": moverCursor(0, -1, shift); break;
    case "ArrowDown": moverCursor(0, 1, shift); break;
    case "PageUp": moverCursor(0, -20, shift); break;
    case "PageDown": moverCursor(0, 20, shift); break;
    case "Home": {
      if (shift && doc.ax === null) { doc.ax = doc.cx; doc.ay = doc.cy; } else if (!shift) doc.ax = null;
      const ind = (doc.lineas[doc.cy].match(/^\s*/) || [""])[0].length;
      doc.cx = doc.cx === ind ? 0 : ind;
      break;
    }
    case "End":
      if (shift && doc.ax === null) { doc.ax = doc.cx; doc.ay = doc.cy; } else if (!shift) doc.ax = null;
      doc.cx = doc.lineas[doc.cy].length;
      break;
    case "Enter": foto("enter"); nuevaLinea(); break;
    case "Tab": foto("tab"); insertar("  "); break;
    case "Backspace":
      foto("borrar");
      if (!borrarSeleccion()) {
        if (doc.cx > 0) {
          const l = doc.lineas[doc.cy];
          const n = /^ +$/.test(l.slice(0, doc.cx)) && doc.cx % 2 === 0 ? 2 : 1;  // borra la sangria de 2 en 2
          doc.lineas[doc.cy] = l.slice(0, doc.cx - n) + l.slice(doc.cx);
          doc.cx -= n;
        } else if (doc.cy > 0) {
          doc.cx = doc.lineas[doc.cy - 1].length;
          doc.lineas[doc.cy - 1] += doc.lineas[doc.cy];
          doc.lineas.splice(doc.cy, 1);
          doc.cy--;
        }
      }
      doc.sucio = true;
      break;
    case "Delete":
      foto("borrar");
      if (!borrarSeleccion()) {
        const l = doc.lineas[doc.cy];
        if (doc.cx < l.length) doc.lineas[doc.cy] = l.slice(0, doc.cx) + l.slice(doc.cx + 1);
        else if (doc.cy < doc.lineas.length - 1) { doc.lineas[doc.cy] += doc.lineas[doc.cy + 1]; doc.lineas.splice(doc.cy + 1, 1); }
      }
      doc.sucio = true;
      break;
    case "F5": jugar(); break;
  }
}
let portaInterno = "";
function portapapeles(t) {
  if (t === undefined) return system.clipboard || portaInterno;
  portaInterno = t;
  system.clipboard = t;
}

// ---------------------------------------------------------------- Colores del codigo
function tokens(linea) {
  const r = [];
  let i = 0;
  const empuja = (t, c) => { if (t) r.push({ t, c }); };
  while (i < linea.length) {
    const resto = linea.slice(i);
    let m;
    if (resto.startsWith("//")) { empuja(resto, SINTAXIS.comentario); break; }
    if ((m = resto.match(/^\/\*.*?(\*\/|$)/))) { empuja(m[0], SINTAXIS.comentario); i += m[0].length; continue; }
    if ((m = resto.match(/^("(\\.|[^"\\])*"?|'(\\.|[^'\\])*'?|`(\\.|[^`\\])*`?)/))) { empuja(m[0], SINTAXIS.cadena); i += m[0].length; continue; }
    if ((m = resto.match(/^\d[\d._]*/))) { empuja(m[0], SINTAXIS.numero); i += m[0].length; continue; }
    if ((m = resto.match(/^[A-Za-z_$áéíóúñÁÉÍÓÚÑ][\wáéíóúñÁÉÍÓÚÑ$]*/))) {
      const w = m[0], sig = linea.slice(i + w.length).trimStart()[0];
      empuja(w, PALABRAS.has(w) ? SINTAXIS.clave : APIS.has(w) ? SINTAXIS.api : sig === "(" ? SINTAXIS.funcion : SINTAXIS.texto);
      i += w.length;
      continue;
    }
    empuja(linea[i], SINTAXIS.texto);
    i++;
  }
  return r;
}

// ---------------------------------------------------------------- Editor de codigo (dibujo)
let arrastrando = false, toqueInicio = null;
function dibujarCodigo(x, y, w, h) {
  const size = tamCodigo * s, cw = size * 6 / 7, lh = size * 12 / 7 + 3 * s;
  const gutter = (String(doc.lineas.length).length + 1) * cw + 10 * s;
  const visibles = Math.max(1, Math.floor(h / lh));
  const colsVis = Math.max(4, Math.floor((w - gutter - 8 * s) / cw));
  const tx = x + gutter;

  // Raton / dedo
  const p = input.pointer;
  for (const t of input.newTouches)
    if (dentro(t, x, y, w, h)) {
      toqueInicio = { x: t.x, y: t.y, mov: false };
      foco = "codigo";
      if (!ANDROID) {
        posicionar(t);
        if (!input.key("Shift")) { doc.ax = doc.cx; doc.ay = doc.cy; }
        arrastrando = true;
      }
    }
  if (toqueInicio && p.down) {
    if (ANDROID) {
      if (Math.hypot(p.x - toqueInicio.x, p.y - toqueInicio.y) > 12 * s) toqueInicio.mov = true;
      if (toqueInicio.mov) {
        doc.scroll -= input.drag.y / lh;
        doc.scrollX = Math.max(0, doc.scrollX - input.drag.x / cw);
      }
    } else if (arrastrando) posicionar(p);
  }
  if (toqueInicio && !p.down) {
    if (ANDROID && !toqueInicio.mov) { posicionar(toqueInicio); doc.ax = null; doc.seguir = true; }
    toqueInicio = null;
    arrastrando = false;
  }
  function posicionar(t) {
    const fila = Math.floor((t.y - y) / lh + Math.floor(doc.scroll));
    doc.cy = Math.max(0, Math.min(doc.lineas.length - 1, fila));
    doc.cx = Math.max(0, Math.min(doc.lineas[doc.cy].length, Math.round((t.x - tx) / cw + Math.floor(doc.scrollX))));
  }
  if (input.wheel && dentro(p, x, y, w, h)) doc.scroll -= input.wheel * 3;

  // Seguir al cursor
  if (doc.seguir) {
    if (doc.cy < doc.scroll) doc.scroll = doc.cy;
    if (doc.cy >= doc.scroll + visibles) doc.scroll = doc.cy - visibles + 1;
    if (doc.cx < doc.scrollX) doc.scrollX = doc.cx;
    if (doc.cx >= doc.scrollX + colsVis) doc.scrollX = doc.cx - colsVis + 1;
    doc.seguir = false;
  }
  doc.scroll = Math.max(0, Math.min(doc.scroll, Math.max(0, doc.lineas.length - 1)));
  const s0 = Math.floor(doc.scroll), sx = Math.floor(doc.scrollX);

  ui.rect(x, y, w, h, COL.panel);
  ui.rect(x, y, gutter - 4 * s, h, [0.1, 0.1, 0.14]);
  const sel = seleccion();
  for (let i = 0; i < visibles + 1; ++i) {
    const ln = s0 + i;
    if (ln >= doc.lineas.length) break;
    const ly = y + i * lh;
    if (ly + lh > y + h + lh * 0.5) break;
    if (ln === errorLinea) ui.rect(x, ly, w, lh, [0.5, 0.1, 0.12, 0.6]);
    else if (ln === doc.cy) ui.rect(tx - 4 * s, ly, w - gutter + 4 * s, lh, [1, 1, 1, 0.04]);
    // Seleccion
    if (sel && ln >= sel[0] && ln <= sel[2]) {
      const a = ln === sel[0] ? sel[1] : 0, b = ln === sel[2] ? sel[3] : doc.lineas[ln].length + 1;
      const xa = tx + (Math.max(a, sx) - sx) * cw, xb = tx + (Math.min(b, sx + colsVis) - sx) * cw;
      if (xb > xa) ui.rect(xa, ly, xb - xa, lh, [0.3, 0.5, 1, 0.35]);
    }
    const num = String(ln + 1);
    ui.text(num, tx - 12 * s - num.length * cw, ly + (lh - size) / 2, { size, color: ln === doc.cy ? COL.texto : COL.tenue });
    // Texto con colores
    let col = 0;
    for (const tk of tokens(doc.lineas[ln])) {
      const ini = col, fin = col + tk.t.length;
      col = fin;
      if (fin <= sx || ini >= sx + colsVis) continue;
      const a = Math.max(ini, sx), b = Math.min(fin, sx + colsVis);
      ui.text(tk.t.slice(a - ini, b - ini), tx + (a - sx) * cw, ly + (lh - size) / 2, { size, color: tk.c });
    }
  }
  // Cursor
  if (foco === "codigo") {
    const cyv = doc.cy - s0, cxv = doc.cx - sx;
    const px = A.spring("cursorX", tx + cxv * cw, { stiffness: 900, damping: 45 });
    const py = A.spring("cursorY", y + cyv * lh, { stiffness: 900, damping: 45 });
    const brillo = 0.55 + 0.45 * Math.cos(nioro.time * 6);
    if (cyv >= 0 && cyv < visibles && cxv >= 0 && cxv <= colsVis)
      ui.rect(px - 1 * s, py + 2 * s, 2.5 * s, lh - 4 * s, conAlfa(COL.acento, brillo));
  }
  // Barra de desplazamiento
  if (doc.lineas.length > visibles) {
    const bh = Math.max(20 * s, h * visibles / doc.lineas.length);
    const by = y + (h - bh) * (doc.scroll / Math.max(1, doc.lineas.length - visibles));
    ui.rect(x + w - 5 * s, Math.min(by, y + h - bh), 4 * s, bh, [1, 1, 1, 0.18]);
  }
}

// ---------------------------------------------------------------- Campo de texto de una linea
const campos = { nombre: "", buscar: "", chat: "", clave: "" };
function campo(id, x, y, w, h, placeholder, secreto) {
  for (const t of input.newTouches) if (dentro(t, x, y, w, h)) foco = id;
  const activo = A.approach("campo" + id, foco === id ? 1 : 0, 10);
  rrect(x, y, w, h, 6 * s, A.mixColor(COL.panel, COL.panel2, activo));
  ui.rect(x + w / 2 * (1 - activo), y + h - 2 * s, w * activo, 2 * s, COL.acento);
  const size = Math.min(h * 0.4, 18 * s);
  const v = secreto && campos[id] ? "•".repeat(Math.min(30, campos[id].length)) : campos[id];
  const t = v || placeholder;
  ui.text(t, x + 10 * s, y + (h - size) / 2, { size: ajustar(t, size, w - 20 * s), color: v ? COL.texto : COL.tenue });
  if (foco === id && Math.floor(nioro.time * 2) % 2 === 0)
    ui.rect(x + 10 * s + Math.min(anchoTexto(v, size), w - 20 * s), y + h * 0.2, 2 * s, h * 0.6, COL.acento);
}
function teclaCampo(id, ev) {
  if (ev.char !== undefined) { if (!input.key("Ctrl")) campos[id] += ev.char; return; }
  if (ev.key === "Backspace") campos[id] = Array.from(campos[id]).slice(0, -1).join("");
  if (ev.key === "V" && input.key("Ctrl")) campos[id] += portapapeles().split("\n")[0];
  if (ev.key === "Enter") { if (id === "chat") IA.enviarAhora = true; else foco = null; }
}

// ---------------------------------------------------------------- Teclado en pantalla (movil)
const TECLADO = {
  letras: ["1234567890", "qwertyuiop", "asdfghjklñ", ["⇧", ..."zxcvbnm", "⌫"], ["?123", "←", "␣", "→", "↵"]],
  simbolos: ["1234567890", "()[]{}<>=+", "-*/%_&|!?$", ["\"", "'", "`", ";", ":", ",", ".", "#", "@", "⌫"], ["abc", "←", "␣", "→", "↵"]],
};
let tecladoPagina = "letras", mayus = false;
function altoTeclado() { return Math.min(56 * s, H * 0.075) * 5 + 8 * s; }
function teclado(eventos) {
  const sube = A.spring("teclado", 1, { from: 0, stiffness: 260, damping: 22 });
  const kh = Math.min(56 * s, H * 0.075), y0 = H - altoTeclado() * sube;
  ui.rect(0, y0, W, H - y0, [0.05, 0.05, 0.08]);
  TECLADO[tecladoPagina].forEach((fila, f) => {
    const teclas = typeof fila === "string" ? Array.from(fila) : fila;
    const pesos = teclas.map((k) => (k === "␣" ? 4 : k.length > 1 && k !== "⌫" && k !== "⇧" ? 1.5 : 1));
    const total = pesos.reduce((a, b) => a + b, 0);
    let x = 3 * s;
    teclas.forEach((k, i) => {
      const w = (W - 6 * s) * pesos[i] / total;
      const etiqueta = mayus && k.length === 1 ? k.toUpperCase() : k === "␣" ? "espacio" : k;
      const especial = k.length > 1 || "⇧⌫←→↵␣".includes(k);
      if (boton(etiqueta, x + 2 * s, y0 + 4 * s + f * kh, w - 4 * s, kh - 6 * s,
                { fondo: especial ? [0.2, 0.2, 0.28] : [0.15, 0.15, 0.21], size: kh * 0.36, color: k === "⇧" && mayus ? COL.acento : COL.texto })) {
        if (k === "⇧") mayus = !mayus;
        else if (k === "?123") tecladoPagina = "simbolos";
        else if (k === "abc") tecladoPagina = "letras";
        else if (k === "⌫") eventos.push({ key: "Backspace" });
        else if (k === "↵") eventos.push({ key: "Enter" });
        else if (k === "←") eventos.push({ key: "ArrowLeft" });
        else if (k === "→") eventos.push({ key: "ArrowRight" });
        else if (k === "␣") eventos.push({ char: " " });
        else { eventos.push({ char: mayus ? k.toUpperCase() : k }); mayus = false; }
      }
      x += w;
    });
  });
}

// ---------------------------------------------------------------- Jugar
function jugar() {
  if (!proyecto) return;
  if (doc) guardar();
  guardarEstado();
  system.clearError();
  audio.play("click");
  nioro.loadGame(proyecto.dir);
}

// ---------------------------------------------------------------- Vista previa 3D (biblioteca)
const vista = scene.create("sphere", { scale: 2.2, visible: false });
const vistaSuelo = scene.create("cylinder", { scale: [3.4, 0.15, 3.4], material: "Hormigón/Oscuro/Liso", visible: false });
function mostrarVista(si, forma) {
  vista.visible = si; vistaSuelo.visible = si;
  if (!si) { scene.camera.set2D(0, 0, 10); return; }
  scene.light.set([-0.5, -1, -0.6], [1, 0.96, 0.9], 3.2);
  scene.environment.sky([0.55, 0.55, 0.6], [0.8, 0.78, 0.75], [0.22, 0.22, 0.25]);  // reflejos neutros
  scene.environment.background(COL.fondo);
  const horizontal = W > H;
  const mitad = Math.tan(22.5 * Math.PI / 180) * 7;
  const px = horizontal ? mitad * (W / H) * 0.45 : 0, py = horizontal ? 0 : mitad * 0.45;
  scene.camera.set([0, 1.2, 7], [0, 0.2, 0], 45);
  vista.setPosition(px, py + 0.4, 0);
  vistaSuelo.setPosition(px, py - 0.85, 0);
  vista.rotation.y = nioro.time * 0.5;
}

// ---------------------------------------------------------------- Ayuda
let ayudaLineas = null, ayudaScroll = 0;
function cargarAyuda(colsMax) {
  const md = nioro.readText("ayuda.md") || nioro.readText("../docs/api-javascript.md") || "Ayuda no encontrada.";
  const res = [];
  let codigo = false;
  for (const l of md.split("\n")) {
    if (l.startsWith("```")) { codigo = !codigo; continue; }
    const tipo = codigo ? "codigo" : l.startsWith("#") ? "titulo" : l.startsWith("|") ? "tabla" : "texto";
    let t = tipo === "titulo" ? l.replace(/^#+\s*/, "") : tipo === "texto" ? l.replace(/\*\*|`/g, "") : l;
    if (tipo === "tabla") { if (/^\|[-| ]+\|$/.test(t)) continue; t = t.replace(/`/g, "").split("|").slice(1, -1).map((c) => c.trim()).join("  —  "); }
    if (tipo === "texto" || tipo === "tabla") {
      while (t.length > colsMax) {
        let corte = t.lastIndexOf(" ", colsMax);
        if (corte < colsMax * 0.5) corte = colsMax;
        res.push({ t: t.slice(0, corte), tipo });
        t = t.slice(corte).trimStart();
      }
    }
    res.push({ t, tipo });
  }
  return res;
}

// ---------------------------------------------------------------- Biblioteca
let bibTab = "objetos", bibSel = 0, bibScroll = 0, bibResultados = null, bibBusqueda = null, bibTabT = 0;
const FORMAS = ["cube", "sphere", "cylinder", "cone", "torus", "ring", "plane", "quad", "disc", "arc"];
const PARTICULAS = {
  "Explosión": `particles.burst({ position: [0, 1, 0], count: 60, color: [1, 0.7, 0.2], colorEnd: [1, 0.2, 0], size: 0.4, speed: 6, life: 0.9, gravity: [0, -6, 0] });`,
  "Estrellas": `particles.burst({ position: [0, 1, 0], count: 30, shape: "star", color: [1, 0.85, 0.2], size: 0.35, speed: 4, life: 0.8 });`,
  "Corazones": `particles.burst({ position: [0, 1, 0], count: 10, shape: "heart", color: [1, 0.35, 0.5], size: 0.5, speed: 2, direction: [0, 1, 0], spread: 0.4, additive: false });`,
  "Burbujas": `particles.burst({ position: [0, 0, 0], count: 25, shape: "ring", color: [0.8, 0.95, 1], size: 0.4, speed: 1.5, direction: [0, 1, 0], spread: 0.5, life: 1.5, additive: false });`,
  "Humo": `particles.burst({ position: [0, 0, 0], count: 30, color: [0.6, 0.6, 0.6], colorEnd: [0.3, 0.3, 0.3], size: 0.6, sizeEnd: 1.4, speed: 1, direction: [0, 1, 0], spread: 0.3, life: 2, additive: false, alpha: 0.5 });`,
  "Estela": `particles.emitter({ follow: jugador, rate: 50, color: [0.3, 0.6, 1], size: 0.25, life: 0.4 });`,
};
function insertarEnCodigo(t) {
  if (!doc) return;
  foto("insertar");
  insertar(t);
  doc.seguir = true;
  irA("editor");
  foco = "codigo";
  aviso("Insertado en " + doc.archivo);
}

// ---------------------------------------------------------------- Arranque
{
  const e = storage.get("editor", null);
  if (e && e.proyecto && files.exists(e.proyecto + "/main.js")) {
    abrirProyecto(e.proyecto);
    if (archivos.includes(e.archivo)) abrirArchivo(e.archivo);
    doc.cy = Math.min(e.cy || 0, doc.lineas.length - 1);
    doc.cx = Math.min(e.cx || 0, doc.lineas[doc.cy].length);
    doc.scroll = e.scroll || 0;
    pantalla = e.pantalla === "proyectos" ? "proyectos" : "editor";
  }
  errorJuego = system.lastError || "";
  if (errorJuego && doc) {
    const m = errorJuego.match(new RegExp(doc.archivo.replace(".", "\\.") + ":(\\d+)"));
    if (m) { errorLinea = parseInt(m[1], 10) - 1; doc.cy = Math.min(errorLinea, doc.lineas.length - 1); doc.cx = 0; doc.seguir = true; }
  }
}
let confirmarBorrar = null, exportResultado = "";

// =============================================================================
// Bucle principal
// =============================================================================
nioro.onUpdate((dt) => {
  W = nioro.width; H = nioro.height;
  s = Math.max(0.8, Math.min(W, H) / 720 * (ANDROID ? 1.35 : 1));
  const barra = 56 * s;

  // Eventos de teclado (fisico + en pantalla)
  const eventos = [];
  for (const k of input.keyEvents) eventos.push({ key: k });
  for (const ch of Array.from(input.text)) eventos.push({ char: ch });
  const conTeclado = foco && (ANDROID || mostrarTecladoPC) && (pantalla !== "proyectos" || foco === "chat" || foco === "clave");
  if (!conTeclado) A.reset("teclado");
  const altoTec = conTeclado ? altoTeclado() : 0;

  mostrarVista(pantalla === "biblioteca" && bibTab !== "sonidos" && bibTab !== "interfaz");
  if (pantalla !== "biblioteca" && vistaClave) limpiarVista();

  if (pantalla === "proyectos") pantallaProyectos(barra);
  else if (pantalla === "nuevo") pantallaNuevo(barra, altoTec);
  else if (pantalla === "editor") pantallaEditor(barra, altoTec);
  else if (pantalla === "biblioteca") pantallaBiblioteca(barra, altoTec);
  else if (pantalla === "ayuda") pantallaAyuda(barra);
  else if (pantalla === "exportar") pantallaExportar(barra);

  if (conTeclado) teclado(eventos);

  for (const ev of eventos) {
    if (ev.key === "Escape") { foco = null; continue; }
    if (foco === "codigo" && pantalla === "editor" && doc) teclaCodigo(ev);
    else if (foco === "nombre" || foco === "buscar" || foco === "chat" || foco === "clave") teclaCampo(foco, ev);
    else if (ev.key === "F5" && proyecto) jugar();
  }
  if (doc && doc.ultimo === "char" && eventos.some((e) => e.key && e.key.length > 1 && e.key !== "Space" && e.key !== "Shift")) doc.ultimo = "";

  // Asistente IA (encima de todo)
  dibujarPanelIA(altoTec);
  dibujarGlobo(altoTec);

  // Aviso: sube rebotando y se desvanece
  if (avisoT > 0) {
    avisoT -= dt;
    const entra = A.ease.outBack(Math.min(1, (3 - avisoT) / 0.4));
    const size = 16 * s, w = anchoTexto(avisoTexto, size) + 48 * s;
    const y = H - altoTec - 90 * s + (1 - entra) * 80 * s;
    const a = Math.min(1, avisoT);
    rrect((W - w) / 2, y, w, 42 * s, 21 * s, [avisoColor[0] * 0.45, avisoColor[1] * 0.45, avisoColor[2] * 0.45, 0.95 * a]);
    ui.circle((W - w) / 2 + 20 * s, y + 21 * s, 6 * s * (1 + 0.3 * Math.sin(nioro.time * 8)), conAlfa(avisoColor, a));
    ui.text(avisoTexto, W / 2 + 8 * s, y + 13 * s, { size, align: "center", color: [1, 1, 1, a] });
  }
  dibujarTransicion();
});

// ---------------------------------------------------------------- Pantalla: proyectos
function pantallaProyectos(barra) {
  ui.rect(0, 0, W, barra * 1.6, COL.panel);
  ui.rect(0, barra * 1.6 - 3 * s, W * A.ease.outCubic(A.progress(0, 1.2)), 3 * s, conAlfa(COL.acento, 0.6 + 0.4 * A.pulse(0.5)));
  tituloOndulado("NIORO MOTOR GRAP", 24 * s, 22 * s, 30 * s, COL.acento);
  ui.text("Motor gráfico nativo  •  v" + VERSION + "  •  " + nioro.platform, 24 * s, 64 * s, { size: 13 * s, color: COL.tenue });
  if (boton("+ Nuevo proyecto", W - 260 * s, 22 * s, 236 * s, 50 * s, { fondo: COL.acento, color: [0.1, 0.05, 0] })) {
    campos.nombre = ""; irA("nuevo"); foco = "nombre";
  }
  const lista = listarProyectos();
  const top = barra * 1.6 + 20 * s;
  ui.text("Mis proyectos", 24 * s, top, { size: 18 * s, color: COL.texto });
  if (!lista.length) {
    const flecha = Math.abs(Math.sin(nioro.time * 3)) * 12 * s;
    ui.text("↑", W - 150 * s, 90 * s + flecha, { size: 28 * s, color: COL.acento });
    ui.text("Aún no tienes proyectos. Pulsa \"+ Nuevo proyecto\" para crear tu primer juego.", 24 * s, top + 50 * s,
            { size: ajustar("Aún no tienes proyectos. Pulsa \"+ Nuevo proyecto\" para crear tu primer juego.", 16 * s, W - 48 * s), color: COL.tenue });
  }
  const fh = 64 * s;
  lista.forEach((nombre, i) => {
    const e = entrada(i);
    const encima = !ANDROID && dentro(input.pointer, 24 * s, top + 36 * s + i * (fh + 10 * s), W - 48 * s, fh);
    const sube = A.spring("tarjeta" + nombre, encima ? -4 * s : 0, { stiffness: 300, damping: 15 });
    const y = top + 36 * s + i * (fh + 10 * s) + e.dy + sube;
    if (y > H - 80 * s) return;
    const dir = raiz() + "/" + nombre;
    rrect(24 * s + e.dx, y, W - 48 * s, fh, 10 * s, conAlfa(encima ? COL.panel2 : COL.panel, e.a));
    rrect(24 * s + e.dx, y, 8 * s, fh, 4 * s, conAlfa(COL.acento, e.a));
    const bw = Math.min(130 * s, (W - 48 * s) * 0.18);
    ui.text(nombre, 46 * s, y + fh * 0.32, { size: ajustar(nombre, 20 * s, W - 48 * s - bw * 3 - 60 * s), color: COL.texto });
    if (boton("Abrir", W - 24 * s - bw * 3 - 20 * s, y + 10 * s, bw, fh - 20 * s, { fondo: COL.azul })) abrirProyecto(dir);
    if (boton("▶ Jugar", W - 24 * s - bw * 2 - 10 * s, y + 10 * s, bw, fh - 20 * s, { fondo: [0.2, 0.55, 0.3] })) {
      proyecto = { dir, nombre }; doc = null; jugar();
    }
    const conf = confirmarBorrar && confirmarBorrar.n === nombre && nioro.time - confirmarBorrar.t < 3;
    if (boton(conf ? "¿Seguro?" : "Borrar", W - 24 * s - bw, y + 10 * s, bw, fh - 20 * s, { fondo: conf ? COL.rojo : [0.3, 0.15, 0.17] })) {
      if (conf) { files.remove(dir); confirmarBorrar = null; aviso("Proyecto borrado", COL.rojo); }
      else confirmarBorrar = { n: nombre, t: nioro.time };
    }
  });
  const pie = "Carpeta de proyectos: " + raiz();
  ui.text(pie, 24 * s, H - 40 * s, { size: ajustar(pie, 12 * s, W - (ANDROID ? 48 : 250) * s), color: COL.tenue });
  if (!ANDROID && boton("Abrir carpeta", W - 210 * s, H - 56 * s, 186 * s, 40 * s)) system.open(raiz());
}

// ---------------------------------------------------------------- Pantalla: nuevo proyecto
let plantillaSel = 0;
function pantallaNuevo(barra, altoTec) {
  ui.rect(0, 0, W, barra, COL.panel);
  if (boton("← Volver", 12 * s, 8 * s, 130 * s, barra - 16 * s)) { irA(proyecto ? "editor" : "proyectos"); foco = null; }
  ui.text("Nuevo proyecto", W / 2, barra / 2 - 10 * s, { size: 20 * s, align: "center" });
  const y0 = barra + 20 * s;
  ui.text("Nombre", 24 * s, y0, { size: 14 * s, color: COL.tenue });
  campo("nombre", 24 * s, y0 + 24 * s, W - 48 * s, 50 * s, "Mi juego");
  ui.text("Plantilla", 24 * s, y0 + 96 * s, { size: 14 * s, color: COL.tenue });
  const cols = W > H ? 3 : 2, gap = 12 * s;
  const cw = (W - 48 * s - gap * (cols - 1)) / cols, chh = 78 * s;
  PLANTILLAS.forEach((p, i) => {
    const e = entrada(i);
    const x = 24 * s + (i % cols) * (cw + gap) + e.dx, y = y0 + 122 * s + Math.floor(i / cols) * (chh + gap) + e.dy;
    if (y + chh > H - altoTec - 70 * s) return;
    const sel = i === plantillaSel;
    if (ui.button("", x, y, cw, chh, { background: sel ? [p.color[0] * 0.45, p.color[1] * 0.45, p.color[2] * 0.45, 1] : [...COL.panel, 1] })) plantillaSel = i;
    ui.rect(x, y, 6 * s, chh, p.color);
    ui.text(p.nombre, x + 18 * s, y + 16 * s, { size: ajustar(p.nombre, 18 * s, cw - 30 * s), color: COL.texto });
    ui.text(p.texto, x + 18 * s, y + 46 * s, { size: ajustar(p.texto, 13 * s, cw - 30 * s), color: COL.tenue });
    if (sel) ui.text("✓", x + cw - 26 * s, y + 12 * s + Math.sin(nioro.time * 5) * 2 * s, { size: 18 * s * (1 + 0.1 * A.pulse(1.5)), color: COL.acento });
  });
  if (boton("Crear proyecto", W - 264 * s, H - altoTec - 66 * s, 240 * s, 50 * s, { fondo: COL.acento, color: [0.1, 0.05, 0] })) {
    crearProyecto(campos.nombre || PLANTILLAS[plantillaSel].nombre, PLANTILLAS[plantillaSel]);
  }
}

// ---------------------------------------------------------------- Pantalla: editor
function pantallaEditor(barra, altoTec) {
  if (!doc) { irA("proyectos"); return; }
  const estrecho = W < 900 * s;
  ui.rect(0, 0, W, barra, COL.panel);
  let x = 8 * s;
  const bh = barra - 14 * s, by = 7 * s;
  const total = (48 + 110 + (estrecho ? 92 : 150) + 112 + 78 + 100 + 36) * s;
  const k = Math.min(1, (W - 16 * s) / total);  // encoge los botones si no caben
  const btn = (t, w, o) => { const r = boton(t, x, by, w * s * k, bh, o); x += (w + 6) * s * k; return r; };
  if (btn("☰", 48)) { guardar(); guardarEstado(); irA("proyectos"); foco = null; }
  if (btn("▶ Jugar", 110, { fondo: [0.2, 0.6, 0.32] })) jugar();
  if (btn(estrecho ? "Guardar" : "Guardar (Ctrl+S)", estrecho ? 92 : 150)) { guardar(); aviso("Guardado"); }
  if (btn("Biblioteca", 112)) { irA("biblioteca"); foco = null; }
  if (btn("Ayuda", 78)) { irA("ayuda"); foco = null; }
  if (btn("Exportar", 100)) { guardar(); exportResultado = ""; irA("exportar"); foco = null; }
  const titulo = proyecto.nombre + (doc.sucio ? " •" : "");
  if (W - x > 120 * s) ui.text(titulo, W - 16 * s, barra / 2 - 8 * s, { size: ajustar(titulo, 16 * s, W - x - 30 * s), align: "right", color: COL.tenue });

  // Pestanas de archivos
  const ty = barra, th = 38 * s;
  ui.rect(0, ty, W, th, [0.09, 0.09, 0.13]);
  let tx = 8 * s;
  for (const a of archivos) {
    const w = anchoTexto(a, 13 * s) + 28 * s;
    const activo = a === doc.archivo;
    if (ui.button("", tx, ty + 4 * s, w, th - 4 * s, { background: activo ? [...COL.panel, 1] : [0, 0, 0, 0] })) { abrirArchivo(a); foco = "codigo"; }
    ui.text(a, tx + 14 * s, ty + 4 * s + (th - 4 * s - 13 * s) / 2, { size: 13 * s, color: activo ? COL.texto : COL.tenue });
    if (activo) {
      const ux = A.spring("pestanaX", tx, { stiffness: 300, damping: 24 }), uw = A.spring("pestanaW", w, { stiffness: 300, damping: 24 });
      ui.rect(ux, ty + th - 3 * s, uw, 3 * s, COL.acento);
    }
    tx += w + 4 * s;
  }
  if (boton("+", tx, ty + 6 * s, 32 * s, th - 10 * s)) nuevoArchivo();

  // Barra de estado (abajo)
  const eh = 32 * s, ey = H - altoTec - eh;
  // Codigo
  dibujarCodigo(0, ty + th, W, ey - ty - th);
  ui.rect(0, ey, W, eh, errorJuego ? [0.45, 0.08, 0.1] : [0.09, 0.09, 0.13]);
  const info = errorJuego ? "Error: " + errorJuego.split("\n")[0] : "Línea " + (doc.cy + 1) + ", columna " + (doc.cx + 1) + "   •   F5 / Ctrl+R: jugar   •   Ctrl+Z: deshacer";
  ui.text(info, 12 * s, ey + (eh - 12 * s) / 2, { size: ajustar(info, 12 * s, W - 220 * s), color: errorJuego ? [1, 0.85, 0.8] : COL.tenue });
  let bx = W - 8 * s;
  const peq = (t, w) => { bx -= w * s + 4 * s; return boton(t, bx, ey + 3 * s, w * s, eh - 6 * s, { size: 12 * s }); };
  if (peq("A+", 36)) { tamCodigo = Math.min(30, tamCodigo + 1); storage.set("tamCodigo", tamCodigo); }
  if (peq("A-", 36)) { tamCodigo = Math.max(8, tamCodigo - 1); storage.set("tamCodigo", tamCodigo); }
  if (errorJuego && peq("✕", 30)) { errorJuego = ""; errorLinea = -1; system.clearError(); }
  if (peq("Teclado", 70)) {
    if (ANDROID) foco = foco ? null : "codigo";
    else mostrarTecladoPC = !mostrarTecladoPC;
  }
}

// ---------------------------------------------------------------- Pantalla: biblioteca
const PESTANAS = [
  ["materiales", "Materiales"], ["objetos", "Objetos"], ["animaciones", "Animaciones"], ["texturas", "Texturas"],
  ["fisicas", "Físicas"], ["efectos", "Efectos"], ["interfaz", "Interfaz"], ["sonidos", "Sonidos"],
];
const CATALOGO = {
  objetos: { cat: () => biblioteca.objetos, inicial: "Normal Clásico Natural", codigo: (n) => 'const objeto = biblioteca.crear("' + n + '", { position: [0, 0, 0] });' },
  animaciones: { cat: () => biblioteca.animaciones, inicial: "Normal Media Seno", codigo: (n) => 'biblioteca.animar(objeto, "' + n + '");' },
  texturas: { cat: () => biblioteca.texturas, inicial: "Normal Uno", codigo: (n) => 'objeto.setImage(biblioteca.textura("' + n + '"));' },
  fisicas: { cat: () => biblioteca.fisicas, inicial: "Normal Rebote original Tierra", codigo: (n) => 'biblioteca.aplicarFisica(objeto, "' + n + '");' },
  efectos: { cat: () => biblioteca.efectos, inicial: "Normal", codigo: (n) => 'biblioteca.efecto("' + n + '", [0, 1, 0]);' },
  interfaz: {
    cat: () => biblioteca.interfaz, inicial: "Violeta Original Morado", plural: "widgets",
    codigo: (n) => {
      const [ancho, alto] = estilo.tamano(n.split("/")[0]);
      return '// dentro de nioro.onUpdate (se dibuja en cada frame):\nbiblioteca.dibujar("' + n + '", 20, 20, ' + ancho + ', ' + alto + ');';
    },
  },
};
// Vista previa 2D de un widget de la Interfaz (estilo Nioro Box), con su fondo
function vistaInterfaz(nombre, x, y, w, h) {
  const p = nombre.split("/");
  estilo.usar({ tema: p[1], acento: p[3] });
  estilo.escala(s);
  estilo.fondo(p[1], x, y, w, h, 16 * s);
  const [tw, th] = estilo.tamano(p[0]);
  const k = Math.min((w - 40 * s) / tw, (h - 40 * s) / th, 1.6 * s);
  const ww = tw * k, hh = th * k;
  estilo.escala(k);
  const toque = biblioteca.dibujar(nombre, x + (w - ww) / 2, y + (h - hh) / 2, ww, hh);
  estilo.escala(s);
  if (toque !== null) aviso("Tocaste: " + toque);
}
let vistaExtra = null, vistaClave = "", vistaT = 0;
function limpiarVista() {
  if (vistaExtra) { (Array.isArray(vistaExtra) ? vistaExtra : [vistaExtra]).forEach((o) => o && o.destroy && o.destroy()); vistaExtra = null; }
  if (vistaEmisor) { vistaEmisor.remove(); vistaEmisor = null; }
  vistaClave = "";
}
let vistaEmisor = null;
function prepararVista(tab, nombre) {
  const clave = tab + ":" + nombre;
  const px = vista.position.x, py = vista.position.y;
  if (clave !== vistaClave) {
    limpiarVista();
    vistaClave = clave; vistaT = nioro.time;
    vista.setMaterial("Plástico/Azul/Claro/Satinado"); vista.setImage(""); vista.setScale(2.2); vista.setColor(1, 1, 1); vista.alpha = 1;
    if (tab === "objetos") {
      vistaExtra = biblioteca.crear(nombre, { position: [px, py - 0.85, 0] });
      const k = 2.2 / Math.max(1.5, ...vistaExtra.partes.map((q) => q.y + q.sy / 2));
      vistaExtra.setScale(k); vistaExtra.y = py - 0.85; vistaExtra.aplicar();
      biblioteca.animar(vistaExtra, "Aparecer/Normal");
    } else if (tab === "animaciones") {
      vistaExtra = biblioteca.crear("Personaje/Ardilla/Natural/Normal", { position: [px, py - 0.85, 0], scale: 1.4 });
      biblioteca.animar(vistaExtra, nombre);
    } else if (tab === "texturas") {
      vistaExtra = scene.create("cube", { position: [px, py + 0.2, 0], scale: 1.7, material: "Plástico/Blanco/Muy Claro" });
      vistaExtra.setImage(biblioteca.textura(nombre));
      biblioteca.animar(vistaExtra, "Girar/Lenta/Suave");
    } else if (tab === "fisicas") {
      vistaExtra = [scene.create("cube", { position: [px, py - 0.95, 0], scale: [3.4, 0.2, 3.4], visible: false, body: { static: true } })];
    } else if (tab === "efectos") {
      vistaEmisor = biblioteca.efecto(nombre, [px, py, 0.5]);
    }
  }
  if (tab === "fisicas" && Array.isArray(vistaExtra) && (vistaExtra.length < 2 || nioro.time - vistaT > 3)) {
    if (vistaExtra[1]) vistaExtra.pop().destroy();
    vistaT = nioro.time;
    const bola = scene.create("sphere", { position: [px, py + 1.8, 0], scale: 0.7, material: "Plástico/Rojo/Pulido" });
    biblioteca.aplicarFisica(bola, nombre);
    vistaExtra.push(bola);
  }
  if (tab === "efectos" && !vistaEmisor && nioro.time - vistaT > 1.4) { vistaT = nioro.time; biblioteca.efecto(nombre, [px, py, 0.5]); }
  vista.visible = false;
  vistaSuelo.visible = true;
}

function pantallaBiblioteca(barra, altoTec) {
  ui.rect(0, 0, W, barra, COL.panel);
  if (boton("← Código", 8 * s, 7 * s, 120 * s, barra - 14 * s)) { irA(proyecto ? "editor" : "proyectos"); foco = proyecto ? "codigo" : null; limpiarVista(); }
  let x = 136 * s;
  const tw = (W - 144 * s) / PESTANAS.length - 4 * s;
  for (const [id, nombre] of PESTANAS) {
    if (boton(nombre, x, 7 * s, tw, barra - 14 * s, { fondo: bibTab === id ? COL.acento : COL.panel2, color: bibTab === id ? [0.1, 0.05, 0] : COL.texto, size: Math.min(15 * s, tw / 7), id: "tab" + id })) {
      if (bibTab !== id) { bibTab = id; bibSel = 0; bibScroll = 0; bibTabT = nioro.time; bibBusqueda = null; campos.buscar = ""; limpiarVista(); }
    }
    x += tw + 4 * s;
  }
  const horizontal = W > H;
  const lx = 16 * s, ly = barra + 14 * s;
  const lw = horizontal ? W * 0.48 : W - 32 * s;
  const lyFin = H - altoTec - 16 * s;
  const listaY = horizontal ? ly : H * 0.47;
  const fh = 40 * s;

  const lista = (items, alElegir, textoBoton, alInsertar, conBuscador) => {
    const y0 = listaY + (conBuscador ? 60 * s : 0);
    const visibles = Math.max(1, Math.floor((lyFin - y0 - 60 * s) / (fh + 4 * s)));
    if (input.wheel && dentro(input.pointer, lx, y0, lw, lyFin - y0)) bibScroll = Math.max(0, Math.min(items.length - visibles, bibScroll - Math.sign(input.wheel) * 3));
    if (ANDROID && input.pointer.down && dentro(input.pointer, lx, y0, lw, lyFin - y0)) bibScroll = Math.max(0, Math.min(items.length - visibles, bibScroll - input.drag.y / (fh + 4 * s)));
    const ini = Math.floor(bibScroll);
    for (let i = 0; i < visibles && ini + i < items.length; ++i) {
      const e = entrada(i, Math.max(pantallaT, bibTabT));
      const k = ini + i, y = y0 + i * (fh + 4 * s) + e.dy;
      const sel = k === bibSel;
      if (ui.button("", lx, y, lw, fh, { background: [0, 0, 0, 0] })) { bibSel = k; alElegir(items[k], k); audio.play("click", { volume: 0.2 }); }
      rrect(lx + e.dx, y, lw, fh, 10 * s, sel ? conAlfa(COL.acento, 0.16 * e.a) : [1, 1, 1, 0.045 * e.a]);
      ui.roundRect(lx + e.dx, y, lw, fh, 10 * s, sel ? conAlfa(COL.acento, 0.55 * e.a) : [1, 1, 1, 0.07 * e.a], { border: Math.max(1, s) });
      if (sel) rrect(lx + e.dx + 6 * s, y + fh * 0.25, 4 * s, fh * 0.5, 2 * s, COL.acento);
      ui.text(items[k], lx + 14 * s + e.dx + (sel ? 4 * s : 0), y + (fh - 14 * s) / 2, { size: ajustar(items[k], 14 * s, lw - 28 * s), color: conAlfa(sel ? COL.acento : COL.texto, e.a) });
    }
    ui.text(items.length ? (bibSel + 1) + " / " + items.length + (items.length >= 400 ? "+" : "") : "Sin resultados", lx, lyFin - 44 * s, { size: 12 * s, color: COL.tenue });
    if (items.length && boton(textoBoton, lx + lw - 260 * s, lyFin - 52 * s, 260 * s, 44 * s, { fondo: COL.acento, color: [0.1, 0.05, 0], id: "insertarBib" })) alInsertar(items[bibSel]);
  };

  const info = (lineas) => {
    if (!horizontal) return;
    lineas.forEach((l, i) => ui.text(l, W * 0.53, H - altoTec - 150 * s + i * 22 * s, { size: ajustar(l, 13 * s, W * 0.45), color: i ? COL.tenue : COL.texto }));
  };

  if (bibTab === "materiales") {
    campo("buscar", lx, listaY, lw, 48 * s, "Buscar: madera, oro, mármol pulido, neón...");
    if (bibBusqueda !== campos.buscar) {
      bibBusqueda = campos.buscar;
      bibResultados = materials.search(campos.buscar.trim() || "Normal Nuevo Natural Medio", 400).map((id) => materials.name(id));
      bibSel = 0; bibScroll = 0;
    }
    const sel = bibResultados[bibSel];
    if (sel) vista.setMaterial(sel);
    vista.setImage(""); vista.setScale(2.2);
    lista(bibResultados, () => {}, "Insertar en el código", (n) => insertarEnCodigo('"' + n + '"'), true);
    info(["64.000 materiales PBR", "Toca uno para verlo en 3D."]);
  } else if (CATALOGO[bibTab]) {
    const C = CATALOGO[bibTab], cat = C.cat();
    campo("buscar", lx, listaY, lw, 48 * s, "Buscar entre " + cat.count + " " + (C.plural || bibTab) + "...");
    if (bibBusqueda !== campos.buscar) {
      bibBusqueda = campos.buscar;
      bibResultados = cat.lista(campos.buscar.trim() || C.inicial, 400).map((id) => cat.nombre(id));
      bibSel = 0; bibScroll = 0;
    }
    const sel = bibResultados[bibSel];
    if (sel && bibTab === "interfaz") {
      // la interfaz es 2D: se dibuja a la derecha (o arriba en vertical) en lugar de la vista 3D
      if (horizontal) vistaInterfaz(sel, W * 0.52, ly, W * 0.48 - 16 * s, lyFin - 170 * s - ly);
      else vistaInterfaz(sel, lx, ly, lw, listaY - ly - 14 * s);
    } else if (sel) prepararVista(bibTab, sel);
    lista(bibResultados, () => {}, "Insertar en el código", (n) => insertarEnCodigo(C.codigo(n)), true);
    const textos = {
      objetos: ["Objetos listos: árboles, casas, robots, cofres...", "31 familias × 8 formas × 12 temas × 5 tamaños × 4 estilos"],
      animaciones: ["Animaciones para cualquier objeto o entidad", "48 movimientos × 8 velocidades × 6 intensidades × 5 curvas"],
      texturas: ["Texturas generadas por el motor (64×64)", "24 patrones × 16 paletas × 5 escalas × 4 variantes"],
      fisicas: ["Comportamientos físicos listos (la pelota cae cada 3 s)", "24 tipos × 8 masas × 6 rebotes × 6 gravedades × 4 fricciones"],
      efectos: ["Efectos de partículas", "30 tipos × 12 colores × 5 tamaños × 4 cantidades"],
      interfaz: ["Widgets con el estilo de Nioro Box: relojes, tiempo, música...", "16 widgets × 4 temas × 4 aspectos × 8 colores · toca los botones para probarlos"],
    };
    info(textos[bibTab]);
  } else if (bibTab === "sonidos") {
    lista(audio.presets, (n) => audio.play(n), "Insertar en el código", (n) => insertarEnCodigo('audio.play("' + n + '");'));
    info(["Toca un sonido para escucharlo.", "Se generan con el sintetizador del motor; crea los tuyos con", "audio.play({ wave, freq, freqEnd, sustain })"]);
  }
}

// ---------------------------------------------------------------- Pantalla: ayuda
function pantallaAyuda(barra) {
  ui.rect(0, 0, W, barra, COL.panel);
  if (boton("← Código", 8 * s, 7 * s, 120 * s, barra - 14 * s)) { irA(proyecto ? "editor" : "proyectos"); }
  ui.text("Ayuda: API de JavaScript", W / 2, barra / 2 - 9 * s, { size: 18 * s, align: "center" });
  const size = 13 * s, cw = size * 6 / 7, lh = size * 12 / 7 + 4 * s;
  const cols = Math.floor((W - 48 * s) / cw);
  if (!ayudaLineas || ayudaLineas.cols !== cols) { ayudaLineas = cargarAyuda(cols); ayudaLineas.cols = cols; }
  const y0 = barra + 12 * s, visibles = Math.floor((H - y0) / lh);
  if (input.wheel) ayudaScroll -= input.wheel * 3;
  if (input.pointer.down) ayudaScroll -= input.drag.y / lh;
  ayudaScroll = Math.max(0, Math.min(ayudaScroll, ayudaLineas.length - visibles));
  for (let i = 0; i < visibles; ++i) {
    const l = ayudaLineas[Math.floor(ayudaScroll) + i];
    if (!l) break;
    const y = y0 + i * lh;
    if (l.tipo === "codigo") {
      ui.rect(18 * s, y, W - 36 * s, lh, COL.panel);
      let c = 0;
      for (const tk of tokens(l.t.slice(0, cols))) { ui.text(tk.t, 26 * s + c * cw, y + 2 * s, { size, color: tk.c }); c += tk.t.length; }
    } else if (l.tipo === "titulo") ui.text(l.t, 24 * s, y, { size: size * 1.15, color: COL.acento });
    else ui.text(l.t, 24 * s, y + 2 * s, { size, color: l.tipo === "tabla" ? SINTAXIS.api : COL.texto });
  }
}

// ---------------------------------------------------------------- Pantalla: exportar
function pantallaExportar(barra) {
  ui.rect(0, 0, W, barra, COL.panel);
  if (boton("← Código", 8 * s, 7 * s, 120 * s, barra - 14 * s)) irA("editor");
  ui.text("Exportar \"" + proyecto.nombre + "\"", W / 2, barra / 2 - 9 * s, { size: 18 * s, align: "center" });
  const x = 32 * s, w = W - 64 * s;
  let y = barra + 30 * s;
  const sistema = { windows: "Windows", mac: "Mac", linux: "Linux", android: "Android" }[nioro.platform];

  ui.text("Para este equipo (" + sistema + ")", x, y, { size: 20 * s, color: COL.texto });
  y += 34 * s;
  if (ANDROID) {
    ui.text("Para crear el instalable de Windows o Mac, abre este proyecto en Nioro Motor Grap para PC.", x, y,
            { size: ajustar("Para crear el instalable de Windows o Mac, abre este proyecto en Nioro Motor Grap para PC.", 14 * s, w), color: COL.tenue });
    y += 40 * s;
  } else {
    ui.text("Crea un .zip con tu juego listo para jugar, sin instalar nada más.", x, y, { size: 14 * s, color: COL.tenue });
    y += 34 * s;
    if (boton("Exportar para " + sistema, x, y, 300 * s, 54 * s, { fondo: COL.acento, color: [0.1, 0.05, 0] })) {
      guardar();
      exportResultado = system.exportProject(proyecto.dir, proyecto.nombre);
      if (exportResultado.startsWith("ERROR")) { audio.play("perder"); aviso("No se pudo exportar", COL.rojo); }
      else { audio.play("ganar"); aviso("¡Exportado!"); }
    }
    y += 70 * s;
    if (exportResultado) {
      const ok = !exportResultado.startsWith("ERROR");
      ui.text(ok ? "Listo:" : "Error:", x, y, { size: 14 * s, color: ok ? COL.verde : COL.rojo });
      ui.text(exportResultado, x, y + 24 * s, { size: ajustar(exportResultado, 13 * s, w), color: COL.texto });
      if (ok && boton("Abrir carpeta", x, y + 52 * s, 200 * s, 44 * s)) system.open(exportResultado.replace(/[\\/][^\\/]*$/, ""));
      y += 110 * s;
    }
  }
  y += 10 * s;
  ui.rect(x, y, w * A.ease.outCubic(A.progress(pantallaT, 0.6, 0.2)), 1 * s, COL.borde);
  y += 24 * s;
  ui.text("Android (APK)", x, y, { size: 20 * s, color: COL.texto });
  y += 32 * s;
  const idApp = idAndroid(proyecto.nombre);
  ui.text("Nombre: " + proyecto.nombre + "    Identificador: " + idApp, x, y, { size: ajustar("Nombre: " + proyecto.nombre + "    Identificador: " + idApp, 13 * s, w), color: COL.tenue });
  y += 30 * s;
  if (apkEstado === "compilando") {
    rrect(x, y, 300 * s, 54 * s, 10 * s, COL.panel2);
    cargando(x + 34 * s, y + 27 * s, 14 * s, COL.verde);
    ui.text("Compilando APK...", x + 64 * s, y + 18 * s, { size: 16 * s, color: COL.texto });
    if (nioro.time - apkT > 0.15) {   // deja ver la animacion antes de trabajar
      guardar();
      apkResultado = system.buildApk(proyecto.dir, proyecto.nombre, idApp);
      apkEstado = "";
      if (apkResultado.startsWith("ERROR")) { audio.play("perder"); aviso("No se pudo compilar el APK", COL.rojo); }
      else { audio.play("ganar"); aviso("¡APK listo!"); confeti(x + 150 * s, y + 27 * s); }
    }
  } else if (boton("Compilar APK", x, y, 300 * s, 54 * s, { fondo: COL.verde, color: [0.03, 0.15, 0.06], id: "compilarApk" })) {
    apkEstado = "compilando"; apkT = nioro.time; apkResultado = "";
  }
  y += 70 * s;
  if (apkResultado) {
    const ok = !apkResultado.startsWith("ERROR");
    ui.text(ok ? (ANDROID ? "Guardado en Descargas. Se abrirá el instalador:" : "APK listo:") : "Error:", x, y, { size: 14 * s, color: ok ? COL.verde : COL.rojo });
    ui.text(apkResultado, x, y + 24 * s, { size: ajustar(apkResultado, 13 * s, w), color: COL.texto });
    if (ok && !ANDROID && boton("Abrir carpeta", x, y + 52 * s, 200 * s, 44 * s, { id: "abrirApk" })) system.open(apkResultado.replace(/[\\/][^\\/]*$/, ""));
    y += 110 * s;
  } else {
    const lineas = ANDROID
      ? ["El APK se guarda en Descargas/Nioro y se abre el instalador.", "La primera vez Android te pedirá permiso para instalar apps de Nioro."]
      : ["Crea un .apk listo para instalar en cualquier Android 7 o más nuevo.", "Pásalo al teléfono (cable, correo o nube) y ábrelo para instalarlo."];
    for (const l of lineas) { ui.text(l, x, y, { size: ajustar(l, 13 * s, w), color: COL.tenue }); y += 24 * s; }
  }
}

let apkEstado = "", apkT = 0, apkResultado = "";
function idAndroid(nombre) {
  let seg = Array.from(nombre.normalize ? nombre.normalize("NFD") : nombre).filter((c) => /[a-zA-Z0-9]/.test(c)).join("").toLowerCase();
  if (!seg || /^[0-9]/.test(seg)) seg = "juego" + seg;
  return "com.nioro." + seg;
}

// Asistente IA en globo flotante
nioro.include("ia.js");
