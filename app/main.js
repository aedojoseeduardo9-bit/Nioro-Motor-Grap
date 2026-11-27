// =============================================================================
// Nioro Motor Grap - la aplicacion del motor.
// Proyectos, editor de codigo, biblioteca, ayuda, jugar y exportar.
// Esta hecha con el propio motor (JavaScript sobre el nucleo en C++).
// =============================================================================

const ANDROID = nioro.platform === "android";
const VERSION = "0.5";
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
  "console JSON Date Array Object String Number").split(" "));

scene.camera.set2D(0, 0, 10);
scene.environment.background(COL.fondo);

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

function boton(texto, x, y, w, h, o) {
  o = o || {};
  const fondo = o.fondo || COL.panel2;
  const r = ui.button("", x, y, w, h, { background: [fondo[0], fondo[1], fondo[2], o.alfa === undefined ? 1 : o.alfa] });
  const size = ajustar(texto, o.size || Math.min(h * 0.38, 18 * s), w - 12 * s);
  ui.text(texto, x + w / 2, y + (h - size) / 2, { size, align: "center", color: o.color || COL.texto });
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
  pantalla = "editor";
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
  if (foco === "codigo" && Math.floor(nioro.time * 2) % 2 === 0) {
    const cyv = doc.cy - s0, cxv = doc.cx - sx;
    if (cyv >= 0 && cyv < visibles && cxv >= 0 && cxv <= colsVis)
      ui.rect(tx + cxv * cw - 1 * s, y + cyv * lh + 2 * s, 2 * s, lh - 4 * s, COL.acento);
  }
  // Barra de desplazamiento
  if (doc.lineas.length > visibles) {
    const bh = Math.max(20 * s, h * visibles / doc.lineas.length);
    const by = y + (h - bh) * (doc.scroll / Math.max(1, doc.lineas.length - visibles));
    ui.rect(x + w - 5 * s, Math.min(by, y + h - bh), 4 * s, bh, [1, 1, 1, 0.18]);
  }
}

// ---------------------------------------------------------------- Campo de texto de una linea
const campos = { nombre: "", buscar: "" };
function campo(id, x, y, w, h, placeholder) {
  for (const t of input.newTouches) if (dentro(t, x, y, w, h)) foco = id;
  ui.rect(x, y, w, h, foco === id ? COL.panel2 : COL.panel);
  ui.rect(x, y + h - 2 * s, w, 2 * s, foco === id ? COL.acento : COL.borde);
  const size = Math.min(h * 0.4, 18 * s);
  const v = campos[id];
  const t = v || placeholder;
  ui.text(t, x + 10 * s, y + (h - size) / 2, { size: ajustar(t, size, w - 20 * s), color: v ? COL.texto : COL.tenue });
  if (foco === id && Math.floor(nioro.time * 2) % 2 === 0)
    ui.rect(x + 10 * s + Math.min(anchoTexto(v, size), w - 20 * s), y + h * 0.2, 2 * s, h * 0.6, COL.acento);
}
function teclaCampo(id, ev) {
  if (ev.char !== undefined) { if (!input.key("Ctrl")) campos[id] += ev.char; return; }
  if (ev.key === "Backspace") campos[id] = Array.from(campos[id]).slice(0, -1).join("");
  if (ev.key === "V" && input.key("Ctrl")) campos[id] += portapapeles().split("\n")[0];
  if (ev.key === "Enter") foco = null;
}

// ---------------------------------------------------------------- Teclado en pantalla (movil)
const TECLADO = {
  letras: ["1234567890", "qwertyuiop", "asdfghjklñ", ["⇧", ..."zxcvbnm", "⌫"], ["?123", "←", "␣", "→", "↵"]],
  simbolos: ["1234567890", "()[]{}<>=+", "-*/%_&|!?$", ["\"", "'", "`", ";", ":", ",", ".", "#", "@", "⌫"], ["abc", "←", "␣", "→", "↵"]],
};
let tecladoPagina = "letras", mayus = false;
function altoTeclado() { return Math.min(56 * s, H * 0.075) * 5 + 8 * s; }
function teclado(eventos) {
  const kh = Math.min(56 * s, H * 0.075), y0 = H - altoTeclado();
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
let bibTab = "materiales", bibSel = 0, bibScroll = 0, bibResultados = null, bibBusqueda = null;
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
  pantalla = "editor";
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
  const conTeclado = foco && (ANDROID || mostrarTecladoPC) && pantalla !== "proyectos";
  const altoTec = conTeclado ? altoTeclado() : 0;

  mostrarVista(pantalla === "biblioteca" && (bibTab === "materiales" || bibTab === "formas"));
  if (formaEntidad && !(pantalla === "biblioteca" && bibTab === "formas")) { formaEntidad.destroy(); formaEntidad = null; }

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
    else if (foco === "nombre" || foco === "buscar") teclaCampo(foco, ev);
    else if (ev.key === "F5" && proyecto) jugar();
  }
  if (doc && doc.ultimo === "char" && eventos.some((e) => e.key && e.key.length > 1 && e.key !== "Space" && e.key !== "Shift")) doc.ultimo = "";

  // Aviso
  if (avisoT > 0) {
    avisoT -= dt;
    const size = 16 * s, w = anchoTexto(avisoTexto, size) + 40 * s;
    const y = H - altoTec - 90 * s;
    ui.rect((W - w) / 2, y, w, 40 * s, [avisoColor[0] * 0.4, avisoColor[1] * 0.4, avisoColor[2] * 0.4, Math.min(1, avisoT)]);
    ui.text(avisoTexto, W / 2, y + 12 * s, { size, align: "center", color: [1, 1, 1, Math.min(1, avisoT)] });
  }
});

// ---------------------------------------------------------------- Pantalla: proyectos
function pantallaProyectos(barra) {
  ui.rect(0, 0, W, barra * 1.6, COL.panel);
  ui.text("NIORO MOTOR GRAP", 24 * s, 22 * s, { size: 30 * s, color: COL.acento, shadow: true });
  ui.text("Motor gráfico nativo  •  v" + VERSION + "  •  " + nioro.platform, 24 * s, 64 * s, { size: 13 * s, color: COL.tenue });
  if (boton("+ Nuevo proyecto", W - 260 * s, 22 * s, 236 * s, 50 * s, { fondo: COL.acento, color: [0.1, 0.05, 0] })) {
    campos.nombre = ""; pantalla = "nuevo"; foco = "nombre";
  }
  const lista = listarProyectos();
  const top = barra * 1.6 + 20 * s;
  ui.text("Mis proyectos", 24 * s, top, { size: 18 * s, color: COL.texto });
  if (!lista.length) {
    ui.text("Aún no tienes proyectos. Pulsa \"+ Nuevo proyecto\" para crear tu primer juego.", 24 * s, top + 50 * s,
            { size: ajustar("Aún no tienes proyectos. Pulsa \"+ Nuevo proyecto\" para crear tu primer juego.", 16 * s, W - 48 * s), color: COL.tenue });
  }
  const fh = 64 * s;
  lista.forEach((nombre, i) => {
    const y = top + 36 * s + i * (fh + 10 * s);
    if (y > H - 80 * s) return;
    const dir = raiz() + "/" + nombre;
    ui.rect(24 * s, y, W - 48 * s, fh, COL.panel);
    ui.rect(24 * s, y, 6 * s, fh, COL.acento);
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
  if (boton("← Volver", 12 * s, 8 * s, 130 * s, barra - 16 * s)) { pantalla = proyecto ? "editor" : "proyectos"; foco = null; }
  ui.text("Nuevo proyecto", W / 2, barra / 2 - 10 * s, { size: 20 * s, align: "center" });
  const y0 = barra + 20 * s;
  ui.text("Nombre", 24 * s, y0, { size: 14 * s, color: COL.tenue });
  campo("nombre", 24 * s, y0 + 24 * s, W - 48 * s, 50 * s, "Mi juego");
  ui.text("Plantilla", 24 * s, y0 + 96 * s, { size: 14 * s, color: COL.tenue });
  const cols = W > H ? 3 : 2, gap = 12 * s;
  const cw = (W - 48 * s - gap * (cols - 1)) / cols, chh = 78 * s;
  PLANTILLAS.forEach((p, i) => {
    const x = 24 * s + (i % cols) * (cw + gap), y = y0 + 122 * s + Math.floor(i / cols) * (chh + gap);
    if (y + chh > H - altoTec - 70 * s) return;
    const sel = i === plantillaSel;
    if (ui.button("", x, y, cw, chh, { background: sel ? [p.color[0] * 0.45, p.color[1] * 0.45, p.color[2] * 0.45, 1] : [...COL.panel, 1] })) plantillaSel = i;
    ui.rect(x, y, 6 * s, chh, p.color);
    ui.text(p.nombre, x + 18 * s, y + 16 * s, { size: ajustar(p.nombre, 18 * s, cw - 30 * s), color: COL.texto });
    ui.text(p.texto, x + 18 * s, y + 46 * s, { size: ajustar(p.texto, 13 * s, cw - 30 * s), color: COL.tenue });
    if (sel) ui.text("✓", x + cw - 26 * s, y + 12 * s, { size: 18 * s, color: COL.acento });
  });
  if (boton("Crear proyecto", W - 264 * s, H - altoTec - 66 * s, 240 * s, 50 * s, { fondo: COL.acento, color: [0.1, 0.05, 0] })) {
    crearProyecto(campos.nombre || PLANTILLAS[plantillaSel].nombre, PLANTILLAS[plantillaSel]);
  }
}

// ---------------------------------------------------------------- Pantalla: editor
function pantallaEditor(barra, altoTec) {
  if (!doc) { pantalla = "proyectos"; return; }
  const estrecho = W < 900 * s;
  ui.rect(0, 0, W, barra, COL.panel);
  let x = 8 * s;
  const bh = barra - 14 * s, by = 7 * s;
  const total = (48 + 110 + (estrecho ? 92 : 150) + 112 + 78 + 100 + 36) * s;
  const k = Math.min(1, (W - 16 * s) / total);  // encoge los botones si no caben
  const btn = (t, w, o) => { const r = boton(t, x, by, w * s * k, bh, o); x += (w + 6) * s * k; return r; };
  if (btn("☰", 48)) { guardar(); guardarEstado(); pantalla = "proyectos"; foco = null; }
  if (btn("▶ Jugar", 110, { fondo: [0.2, 0.6, 0.32] })) jugar();
  if (btn(estrecho ? "Guardar" : "Guardar (Ctrl+S)", estrecho ? 92 : 150)) { guardar(); aviso("Guardado"); }
  if (btn("Biblioteca", 112)) { pantalla = "biblioteca"; foco = null; }
  if (btn("Ayuda", 78)) { pantalla = "ayuda"; foco = null; }
  if (btn("Exportar", 100)) { guardar(); exportResultado = ""; pantalla = "exportar"; foco = null; }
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
    if (activo) ui.rect(tx, ty + th - 2 * s, w, 2 * s, COL.acento);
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
function pantallaBiblioteca(barra, altoTec) {
  ui.rect(0, 0, W, barra, COL.panel);
  if (boton("← Código", 8 * s, 7 * s, 120 * s, barra - 14 * s)) { pantalla = "editor"; foco = "codigo"; }
  let x = 140 * s;
  for (const [id, nombre] of [["materiales", "Materiales"], ["sonidos", "Sonidos"], ["formas", "Formas"], ["particulas", "Partículas"]]) {
    const w = Math.min(130 * s, (W - 150 * s) / 4 - 6 * s);
    if (boton(nombre, x, 7 * s, w, barra - 14 * s, { fondo: bibTab === id ? COL.acento : COL.panel2, color: bibTab === id ? [0.1, 0.05, 0] : COL.texto })) {
      bibTab = id; bibSel = 0; bibScroll = 0; foco = null;
    }
    x += w + 6 * s;
  }
  const horizontal = W > H;
  const lx = 16 * s, ly = barra + 14 * s;
  const lw = horizontal ? W * 0.48 : W - 32 * s;
  const lyFin = H - altoTec - 16 * s;
  const listaY = horizontal ? ly : H * 0.47;
  const fh = 40 * s;

  const lista = (items, alElegir, textoBoton, alInsertar) => {
    const y0 = listaY + (bibTab === "materiales" ? 60 * s : 0);
    const visibles = Math.max(1, Math.floor((lyFin - y0 - 60 * s) / (fh + 4 * s)));
    if (input.wheel) bibScroll = Math.max(0, Math.min(items.length - visibles, bibScroll - Math.sign(input.wheel) * 3));
    if (ANDROID && input.pointer.down && dentro(input.pointer, lx, y0, lw, lyFin - y0)) bibScroll = Math.max(0, Math.min(items.length - visibles, bibScroll - input.drag.y / (fh + 4 * s)));
    const ini = Math.floor(bibScroll);
    for (let i = 0; i < visibles && ini + i < items.length; ++i) {
      const k = ini + i, y = y0 + i * (fh + 4 * s);
      const sel = k === bibSel;
      if (ui.button("", lx, y, lw, fh, { background: sel ? [0.3, 0.2, 0.1, 1] : [...COL.panel, 1] })) { bibSel = k; alElegir(items[k], k); }
      ui.text(items[k], lx + 12 * s, y + (fh - 14 * s) / 2, { size: ajustar(items[k], 14 * s, lw - 24 * s), color: sel ? COL.acento : COL.texto });
    }
    ui.text(items.length ? (bibSel + 1) + " / " + items.length : "Sin resultados", lx, lyFin - 44 * s, { size: 12 * s, color: COL.tenue });
    if (items.length && boton(textoBoton, lx + lw - 260 * s, lyFin - 52 * s, 260 * s, 44 * s, { fondo: COL.acento, color: [0.1, 0.05, 0] })) alInsertar(items[bibSel]);
  };

  if (bibTab === "materiales") {
    campo("buscar", lx, listaY, lw, 48 * s, "Buscar: madera, oro, mármol pulido, neón...");
    if (bibBusqueda !== campos.buscar) {
      bibBusqueda = campos.buscar;
      bibResultados = materials.search(campos.buscar.trim() || "Normal Nuevo Natural Medio", 500).map((id) => materials.name(id));
      bibSel = 0; bibScroll = 0;
    }
    const sel = bibResultados[bibSel];
    if (sel) vista.setMaterial(sel);
    vista.setImage("");
    lista(bibResultados, () => {}, "Insertar en el código", (n) => insertarEnCodigo('"' + n + '"'));
    ui.text("64.000 materiales  •  toca uno para verlo", horizontal ? W * 0.75 : W / 2, horizontal ? H - altoTec - 60 * s : barra + 20 * s,
            { size: 14 * s, align: "center", color: COL.tenue });
  } else if (bibTab === "sonidos") {
    lista(audio.presets, (n) => audio.play(n), "Insertar en el código", (n) => insertarEnCodigo('audio.play("' + n + '");'));
    if (horizontal) {
      ui.text("Toca un sonido para escucharlo.", W * 0.55, ly + 20 * s, { size: 16 * s, color: COL.texto });
      ui.text("Todos se generan con el sintetizador del motor:", W * 0.55, ly + 52 * s, { size: 13 * s, color: COL.tenue });
      ui.text("no ocupan espacio y puedes crear los tuyos con", W * 0.55, ly + 74 * s, { size: 13 * s, color: COL.tenue });
      ui.text("audio.play({ wave, freq, freqEnd, sustain })", W * 0.55, ly + 96 * s, { size: 13 * s, color: SINTAXIS.api });
    }
  } else if (bibTab === "formas") {
    vista.setMaterial("Plástico/Azul/Claro/Satinado");
    lista(FORMAS, () => {}, "Insertar en el código",
          (n) => insertarEnCodigo('scene.create("' + n + '", { position: [0, 1, 0], material: "Plástico/Rojo" });'));
    previsualizarForma(FORMAS[bibSel]);
  } else if (bibTab === "particulas") {
    const nombres = Object.keys(PARTICULAS);
    lista(nombres, (n) => {
      if (n === "Estela") { aviso("La estela sigue a una entidad: pruébala en tu juego"); return; }
      try { const jugador = { id: -1 }; new Function("jugador", PARTICULAS[n].replace("[0, 1, 0]", "[2, 0, 0]").replace("[0, 0, 0]", "[2, -1, 0]"))(jugador); } catch (e) {}
      audio.play("pop");
    }, "Insertar en el código", (n) => insertarEnCodigo(PARTICULAS[n]));
  }
}
let formaActual = "sphere", formaEntidad = null;
function previsualizarForma(nombre) {
  if (formaActual === nombre && formaEntidad) {
    formaEntidad.setPosition(vista.position.x, vista.position.y, 0);
    formaEntidad.rotation.y = nioro.time * 0.6; formaEntidad.rotation.x = 0.4;
    vista.visible = false;
    return;
  }
  if (formaEntidad) formaEntidad.destroy();
  formaActual = nombre;
  formaEntidad = scene.create(nombre, { scale: 1.8, material: "Plástico/Azul/Claro/Satinado", angle: 270 });
}

// ---------------------------------------------------------------- Pantalla: ayuda
function pantallaAyuda(barra) {
  if (formaEntidad) { formaEntidad.destroy(); formaEntidad = null; }
  ui.rect(0, 0, W, barra, COL.panel);
  if (boton("← Código", 8 * s, 7 * s, 120 * s, barra - 14 * s)) { pantalla = proyecto ? "editor" : "proyectos"; }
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
  if (formaEntidad) { formaEntidad.destroy(); formaEntidad = null; }
  ui.rect(0, 0, W, barra, COL.panel);
  if (boton("← Código", 8 * s, 7 * s, 120 * s, barra - 14 * s)) pantalla = "editor";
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
  ui.rect(x, y, w, 1 * s, COL.borde);
  y += 24 * s;
  ui.text("Android (APK)", x, y, { size: 20 * s, color: COL.texto });
  y += 34 * s;
  const lineas = [
    "El botón \"Compilar APK\" dentro de la app es el siguiente paso del motor.",
    "Mientras tanto: sube el proyecto a GitHub y en Actions → Nioro Build → Run workflow",
    "escribe su carpeta. GitHub crea el APK (y Windows, Mac y Linux) en unos minutos.",
  ];
  for (const l of lineas) { ui.text(l, x, y, { size: ajustar(l, 14 * s, w), color: COL.tenue }); y += 26 * s; }
}
