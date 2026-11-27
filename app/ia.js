// =============================================================================
// Nioro IA: asistente de codigo en un globo flotante.
// Usa Claude (Anthropic) por la API de Mensajes. Cada usuario pone su propia clave;
// se guarda solo en este dispositivo.
// =============================================================================

const IA_MODELO = "claude-opus-5-5";
const IA_URL = "https://api.anthropic.com/v1/messages";

const IA = {
  x: null, y: null, objX: null, objY: null,
  arrastre: null, abierto: false, estado: "reposo", estadoT: 0,
  mensajes: storage.get("chatIA", []), scroll: 0, siguiendo: true,
  conCodigo: true, verClave: false, sinLeer: 0,
  parpadeo: 2, rebote: 0,
};
for (const m of IA.mensajes) m.revelado = m.texto.length;  // los guardados ya se ven completos

const claveIA = () => storage.get("claveIA", "");

function sistemaIA() {
  const ayuda = nioro.readText("ayuda.md") || nioro.readText("../docs/api-javascript.md") || "";
  return "Eres Nioro IA, el asistente de código integrado en Nioro Motor Grap: un motor gráfico nativo " +
    "(núcleo en C++, juegos en JavaScript ejecutado con QuickJS, render en la GPU) que exporta a Windows, Mac y Android.\n\n" +
    "Tu trabajo: ayudar a crear juegos y apps con el motor. Responde siempre en español, claro, amable y breve.\n" +
    "Cuando des código, ponlo en bloques ```js completos y listos para pegar, usando solo la API del motor descrita abajo " +
    "(scene, ui, input, audio, particles, physics, images, storage, anim, net, nioro...). El motor NO es un navegador: " +
    "no uses HTML, DOM, document, window, canvas web, fetch, setTimeout ni librerías externas.\n" +
    "Si el usuario comparte su código, revisa los errores y propón cambios concretos indicando dónde van.\n\n" +
    "# API de JavaScript de Nioro Motor Grap\n\n" + ayuda;
}

function guardarChat() {
  storage.set("chatIA", IA.mensajes.slice(-30).map((m) => ({ rol: m.rol, texto: m.texto, t: 0 })));
}

async function preguntarIA(pregunta) {
  const clave = claveIA();
  if (!clave) { IA.verClave = true; return; }
  IA.mensajes.push({ rol: "user", texto: pregunta, t: nioro.time, revelado: pregunta.length });
  IA.siguiendo = true;
  IA.estado = "pensando"; IA.estadoT = nioro.time;
  audio.play("pop", { volume: 0.4, pitch: 1.3 });

  // Historial (los mensajes deben alternar usuario / asistente).
  const historial = [];
  for (const m of IA.mensajes.slice(-20)) {
    const ultimo = historial[historial.length - 1];
    if (ultimo && ultimo.role === m.rol) ultimo.content += "\n\n" + m.texto;
    else historial.push({ role: m.rol, content: m.texto });
  }
  while (historial.length && historial[0].role !== "user") historial.shift();
  if (IA.conCodigo && doc && proyecto) {
    const ultimo = historial[historial.length - 1];
    ultimo.content = "Mi proyecto \"" + proyecto.nombre + "\", archivo " + doc.archivo + ":\n```js\n" +
      doc.lineas.join("\n") + "\n```\n\n" + ultimo.content;
  }
  const cuerpo = {
    model: IA_MODELO,
    max_tokens: 16000,
    output_config: { effort: "medium" },
    fallbacks: "default",
    system: [{ type: "text", text: sistemaIA(), cache_control: { type: "ephemeral" } }],
    messages: historial,
  };
  const r = await net.request({
    url: IA_URL, method: "POST", timeout: 300, body: JSON.stringify(cuerpo),
    headers: {
      "content-type": "application/json", "x-api-key": clave, "anthropic-version": "2026-10-21",
      "anthropic-beta": "server-side-fallback-2026-07-01",
    },
  });
  let texto = "", error = false;
  try {
    const datos = r.body ? JSON.parse(r.body) : null;
    if (r.status === 200 && datos) {
      if (datos.stop_reason === "refusal") texto = "Lo siento, con eso no puedo ayudarte. ¿Probamos otra cosa?";
      else texto = (datos.content || []).filter((b) => b.type === "text").map((b) => b.text).join("\n").trim();
      if (datos.stop_reason === "max_tokens") texto += "\n\n(La respuesta era muy larga y se cortó.)";
      if (!texto) texto = "(Respuesta vacía)";
    } else {
      error = true;
      const msg = datos && datos.error ? datos.error.message : r.error;
      if (r.status === 401) texto = "La clave de API no es válida. Revísala en ⚙ Clave.";
      else if (r.status === 429) texto = "Demasiadas preguntas seguidas o sin saldo en la cuenta. Espera un momento.";
      else if (r.status >= 500) texto = "El servicio de IA está ocupado. Inténtalo de nuevo en un rato.";
      else if (r.status === 0) texto = "Sin conexión: " + (r.error || "revisa internet");
      else texto = "Error " + r.status + ": " + (msg || "desconocido");
    }
  } catch (e) {
    error = true;
    texto = "No pude leer la respuesta (" + e + ")";
  }
  IA.mensajes.push({ rol: "assistant", texto, t: nioro.time, revelado: 0, error });
  IA.estado = error ? "error" : "hablando"; IA.estadoT = nioro.time;
  IA.siguiendo = true;
  if (!IA.abierto) IA.sinLeer++;
  audio.play(error ? "alerta" : "burbuja", { volume: 0.5 });
  guardarChat();
}

// Separa el texto en partes normales y bloques de codigo ```.
function partesMensaje(texto) {
  const partes = [];
  const re = /```[a-zA-Z]*\n?([\s\S]*?)(```|$)/g;
  let ultimo = 0, m;
  while ((m = re.exec(texto))) {
    if (m.index > ultimo) partes.push({ tipo: "texto", t: texto.slice(ultimo, m.index) });
    partes.push({ tipo: "codigo", t: m[1].replace(/\n$/, "") });
    ultimo = re.lastIndex;
    if (m[2] === "") break;
  }
  if (ultimo < texto.length) partes.push({ tipo: "texto", t: texto.slice(ultimo) });
  return partes;
}

function envolver(texto, cols) {
  const out = [];
  for (const parrafo of texto.split("\n")) {
    let t = parrafo.replace(/\*\*|__/g, "").replace(/^#+\s*/, "").replace(/`/g, "");
    if (!t) { out.push(""); continue; }
    while (t.length > cols) {
      let c = t.lastIndexOf(" ", cols);
      if (c < cols * 0.4) c = cols;
      out.push(t.slice(0, c));
      t = t.slice(c).trimStart();
    }
    out.push(t);
  }
  return out;
}

// ---------------------------------------------------------------- Globo
function dibujarGlobo(altoTec) {
  const R = 34 * s;
  const margen = R + 16 * s;
  if (IA.x === null) { IA.objX = W - margen; IA.objY = H * 0.62; IA.x = IA.objX; IA.y = IA.objY; }
  IA.objX = Math.max(margen, Math.min(W - margen, IA.objX));
  IA.objY = Math.max(margen + 60 * s, Math.min(H - altoTec - margen, IA.objY));
  const p = input.pointer;

  // Arrastrar / tocar
  for (const t of input.newTouches)
    if (Math.hypot(t.x - IA.x, t.y - IA.y) < R * 1.3) {
      IA.arrastre = { id: t.id, dx: t.x - IA.x, dy: t.y - IA.y, sx: t.x, sy: t.y, movido: false };
      input._globoTomado = true;
    }
  if (IA.arrastre) {
    const t = input.touches.find((q) => q.id === IA.arrastre.id);
    if (t) {
      if (Math.hypot(t.x - IA.arrastre.sx, t.y - IA.arrastre.sy) > 10 * s) IA.arrastre.movido = true;
      if (IA.arrastre.movido) { IA.objX = t.x - IA.arrastre.dx; IA.objY = t.y - IA.arrastre.dy; IA.x = IA.objX; IA.y = IA.objY; }
    } else {
      if (!IA.arrastre.movido) {
        IA.abierto = !IA.abierto;
        IA.sinLeer = 0;
        IA.rebote = nioro.time;
        audio.play(IA.abierto ? "burbuja" : "pop", { volume: 0.5 });
        foco = IA.abierto ? (claveIA() ? "chat" : "clave") : null;
      } else {
        IA.objX = IA.x < W / 2 ? margen : W - margen;  // se pega al borde mas cercano
        audio.play("pop", { volume: 0.3, pitch: 0.8 });
      }
      IA.arrastre = null;
    }
  }
  if (!IA.arrastre) {
    IA.x = A.spring("globoX", IA.objX, { stiffness: 120, damping: 12 });
    IA.y = A.spring("globoY", IA.objY, { stiffness: 120, damping: 12 });
  } else { A.reset("globoX"); A.reset("globoY"); A.spring("globoX", IA.x); A.spring("globoY", IA.y); }

  const t = nioro.time;
  const encima = Math.hypot(p.x - IA.x, p.y - IA.y) < R * 1.3 && !ANDROID;
  const escala = A.spring("globoEsc", encima ? 1.14 : 1, { stiffness: 300, damping: 14 }) *
                 (1 + Math.sin(t * 2.2) * 0.03) * (1 + Math.max(0, 1 - (t - IA.rebote) * 3) * Math.sin((t - IA.rebote) * 25) * 0.08);
  const r = R * escala;
  const cx = IA.x, cy = IA.y + Math.sin(t * 1.6) * 4 * s;
  const pensando = IA.estado === "pensando";
  const hablando = IA.estado === "hablando" && IA.mensajes.length && IA.mensajes[IA.mensajes.length - 1].revelado < IA.mensajes[IA.mensajes.length - 1].texto.length;

  // Aura que late
  for (let k = 0; k < 2; ++k) {
    const f = (t * 0.7 + k * 0.5) % 1;
    ui.circle(cx, cy, r * (1.05 + f * 0.6), conAlfa(pensando ? COL.azul : COL.acento, 0.22 * (1 - f)));
  }
  // Sombra y cuerpo
  ui.circle(cx + 3 * s, cy + 6 * s, r, [0, 0, 0, 0.25]);
  const cuerpo = IA.estado === "error" && t - IA.estadoT < 3 ? [0.95, 0.4, 0.4] : pensando ? [0.45, 0.62, 1] : [1, 0.58, 0.22];
  const c = A.mixColor(cuerpo, [1, 1, 1], 0);
  ui.circle(cx, cy, r, c);
  ui.circle(cx, cy + r * 0.12, r * 0.9, aclarar(c, -0.0));
  ui.circle(cx - r * 0.32, cy - r * 0.35, r * 0.32, [1, 1, 1, 0.28]);
  ui.circle(cx - r * 0.42, cy - r * 0.45, r * 0.1, [1, 1, 1, 0.6]);

  // Ojos que siguen al puntero, parpadean y piensan
  IA.parpadeo -= 1 / 60;
  const cerrando = IA.parpadeo < 0;
  if (IA.parpadeo < -0.13) IA.parpadeo = 2 + Math.random() * 3;
  let mx = p.x - cx, my = p.y - cy;
  const ml = Math.hypot(mx, my) || 1;
  mx /= ml; my /= ml;
  if (pensando) { mx = Math.cos(t * 5); my = Math.sin(t * 5) * 0.6; }
  for (const lado of [-1, 1]) {
    const ex = cx + lado * r * 0.3, ey = cy - r * 0.08;
    if (encima && !pensando) {
      ui.text("^", ex - r * 0.12, ey - r * 0.16, { size: r * 0.42, color: [0.15, 0.08, 0.05] });
    } else if (cerrando) {
      ui.rect(ex - r * 0.17, ey - r * 0.02, r * 0.34, r * 0.06, [0.15, 0.08, 0.05]);
    } else {
      ui.circle(ex, ey, r * 0.2, [1, 1, 1]);
      ui.circle(ex + mx * r * 0.07, ey + my * r * 0.07, r * 0.11, [0.12, 0.08, 0.1]);
      ui.circle(ex + mx * r * 0.07 - r * 0.04, ey + my * r * 0.07 - r * 0.04, r * 0.035, [1, 1, 1]);
    }
  }
  // Mejillas
  ui.circle(cx - r * 0.52, cy + r * 0.18, r * 0.12, [1, 0.45, 0.55, 0.45]);
  ui.circle(cx + r * 0.52, cy + r * 0.18, r * 0.12, [1, 0.45, 0.55, 0.45]);
  // Boca: sonrie, habla o se pone triste
  if (hablando) {
    ui.circle(cx, cy + r * 0.3, r * (0.07 + 0.08 * Math.abs(Math.sin(t * 16))), [0.25, 0.08, 0.08]);
  } else if (pensando) {
    ui.circle(cx, cy + r * 0.32, r * 0.05, [0.25, 0.08, 0.08]);
  } else {
    const triste = IA.estado === "error" && t - IA.estadoT < 3;
    for (let k = 0; k <= 6; ++k) {
      const a = Math.PI * (0.2 + 0.6 * k / 6);
      const yy = triste ? cy + r * 0.42 - Math.sin(a) * r * 0.12 : cy + r * 0.18 + Math.sin(a) * r * 0.16;
      ui.circle(cx + Math.cos(a) * r * 0.26, yy, r * 0.045, [0.25, 0.08, 0.08]);
    }
  }
  // Pensando: puntos que giran sobre la cabeza
  if (pensando)
    for (let k = 0; k < 3; ++k) {
      const a = t * 4 + k * 2.1;
      ui.circle(cx + Math.cos(a) * r * 0.9, cy - r * 1.25 + Math.sin(a) * r * 0.2, r * 0.1, conAlfa(COL.azul, 0.6 + 0.4 * Math.sin(a)));
    }
  // Estrellita que orbita
  const ea = t * 1.3;
  ui.text("★", cx + Math.cos(ea) * r * 1.25 - r * 0.12, cy + Math.sin(ea) * r * 0.5 - r * 0.9, { size: r * 0.28, color: [1, 0.9, 0.4, 0.5 + 0.5 * Math.sin(t * 3)] });
  // Mensajes sin leer
  if (IA.sinLeer > 0) {
    const b = 1 + Math.abs(Math.sin(t * 4)) * 0.15;
    ui.circle(cx + r * 0.75, cy - r * 0.75, r * 0.3 * b, COL.rojo);
    ui.text(String(IA.sinLeer), cx + r * 0.75, cy - r * 0.86, { size: r * 0.28, align: "center" });
  }
}

// ---------------------------------------------------------------- Panel de chat
function dibujarPanelIA(altoTec) {
  const k = A.spring("panelIA", IA.abierto ? 1 : 0, { stiffness: 240, damping: 19 });
  if (k < 0.02) return;
  const R = 34 * s;
  const pw = Math.min(W - 24 * s, 460 * s), ph = Math.min(H - altoTec - 90 * s, (ANDROID ? 620 : 560) * s);
  const derecha = IA.x > W / 2;
  const x0 = derecha ? Math.max(12 * s, IA.x - pw + R) : Math.min(W - pw - 12 * s, IA.x - R);
  const arriba = IA.y > H / 2;
  const y0 = arriba ? Math.max(12 * s, IA.y - R * 1.4 - ph) : Math.min(H - altoTec - ph - 12 * s, IA.y + R * 1.4);
  // Escala desde el globo
  const px = IA.x + (x0 - IA.x) * k, py = IA.y + (y0 - IA.y) * k, w = pw * k, h = ph * k;
  const a = Math.min(1, k * 1.5);
  rrect(px + 6 * s, py + 10 * s, w, h, 18 * s * k, [0, 0, 0, 0.35 * a]);
  rrect(px, py, w, h, 18 * s * k, conAlfa(COL.panel, 0.98 * a));
  if (k < 0.85) return;

  // Cabecera
  rrect(x0, y0, pw, 58 * s, 18 * s, conAlfa(COL.acento, 0.95));
  ui.rect(x0, y0 + 40 * s, pw, 18 * s, conAlfa(COL.acento, 0.95));
  ui.text("Nioro IA", x0 + 18 * s, y0 + 12 * s, { size: 20 * s, color: [0.12, 0.05, 0] });
  ui.text("Claude Opus 5.5 • Anthropic", x0 + 18 * s, y0 + 38 * s, { size: 11 * s, color: [0.25, 0.12, 0.02] });
  if (boton("✕", x0 + pw - 50 * s, y0 + 12 * s, 38 * s, 34 * s, { fondo: [1, 1, 1], alfa: 0.25, color: [0.12, 0.05, 0], id: "iaCerrar" })) {
    IA.abierto = false; foco = null;
  }
  if (boton(IA.verClave ? "Chat" : "Clave", x0 + pw - 130 * s, y0 + 12 * s, 72 * s, 34 * s,
            { fondo: [1, 1, 1], alfa: 0.25, color: [0.12, 0.05, 0], id: "iaClave" })) {
    IA.verClave = !IA.verClave;
    foco = IA.verClave ? "clave" : "chat";
    campos.clave = "";
  }
  const cx = x0 + 16 * s, cw = pw - 32 * s;
  let y = y0 + 74 * s;

  if (IA.verClave || !claveIA()) {
    // Configurar la clave
    const textos = [
      "Para usar el asistente necesitas una clave de API",
      "de Anthropic (Claude). Créala en:",
      "console.anthropic.com → API Keys",
      "",
      "Se guarda solo en este dispositivo.",
    ];
    textos.forEach((tx, i) => ui.text(tx, cx, y + i * 22 * s, { size: ajustar(tx, 13 * s, cw), color: i === 2 ? COL.azul : COL.texto }));
    y += textos.length * 22 * s + 12 * s;
    const actual = claveIA();
    if (actual) ui.text("Clave actual: " + actual.slice(0, 10) + "••••" + actual.slice(-4), cx, y, { size: 12 * s, color: COL.verde });
    y += 26 * s;
    campo("clave", cx, y, cw, 46 * s, "Pega aquí tu clave (sk-ant-...)", true);
    y += 58 * s;
    if (boton("Pegar", cx, y, 110 * s, 42 * s, { id: "iaPegar" })) campos.clave = portapapeles().trim();
    if (boton("Guardar clave", cx + cw - 170 * s, y, 170 * s, 42 * s, { fondo: COL.acento, color: [0.12, 0.05, 0], id: "iaGuardarClave" })) {
      const v = campos.clave.trim();
      if (v.length > 20) {
        storage.set("claveIA", v); campos.clave = ""; IA.verClave = false; foco = "chat";
        aviso("Clave guardada. ¡Pregúntame lo que quieras!"); confeti(IA.x, IA.y);
      } else aviso("Esa clave parece incompleta", COL.rojo);
    }
    if (actual && boton("Borrar clave", cx, y + 54 * s, 150 * s, 38 * s, { fondo: [0.35, 0.12, 0.14], id: "iaBorrarClave" })) {
      storage.remove("claveIA"); aviso("Clave borrada", COL.rojo);
    }
    return;
  }

  // Mensajes
  const entradaH = 50 * s, chipsH = 34 * s;
  const areaY = y0 + 66 * s, areaH = ph - 66 * s - entradaH - chipsH - 24 * s;
  const size = 13 * s, chw = size * 6 / 7, lh = size * 12 / 7 + 4 * s;
  const cols = Math.max(10, Math.floor((cw - 24 * s) / chw));
  // Construir filas
  const filas = [];
  if (!IA.mensajes.length) {
    for (const tx of ["¡Hola! Soy Nioro IA.", "Pídeme código para tu juego, que revise", "un error o que te explique la API.", "",
                      "Ejemplos:", "• Haz que la pelota rebote en las paredes", "• Añade un marcador de puntos", "• ¿Por qué no se mueve mi personaje?"])
      filas.push({ tipo: "ayuda", t: tx });
  }
  IA.mensajes.forEach((m, mi) => {
    m.revelado = Math.min(m.texto.length, (m.revelado || 0) + (m.rol === "assistant" ? 240 / 60 : 9999));
    const visible = m.texto.slice(0, Math.floor(m.revelado));
    filas.push({ tipo: "inicio", rol: m.rol, mi });
    if (m.rol === "user") {
      for (const l of envolver(m.texto, cols - 6)) filas.push({ tipo: "usuario", t: l, mi });
    } else {
      for (const parte of partesMensaje(visible)) {
        if (parte.tipo === "texto") for (const l of envolver(parte.t.trim(), cols - 2)) filas.push({ tipo: "ia", t: l, mi, error: m.error });
        else {
          const lineas = parte.t.split("\n");
          lineas.forEach((l) => filas.push({ tipo: "codigo", t: l.slice(0, cols - 3), mi }));
          if (m.revelado >= m.texto.length) filas.push({ tipo: "botones", codigo: parte.t, mi });
        }
      }
    }
    filas.push({ tipo: "espacio" });
  });
  if (IA.estado === "pensando") filas.push({ tipo: "pensando" });
  const altoFila = (f) => (f.tipo === "botones" ? 44 * s : f.tipo === "inicio" ? 6 * s : f.tipo === "espacio" ? 10 * s : f.tipo === "pensando" ? 40 * s : lh);
  const total = filas.reduce((acc, f) => acc + altoFila(f), 0);
  const maxScroll = Math.max(0, total - areaH);
  if (dentro(input.pointer, x0, areaY, pw, areaH)) {
    if (input.wheel) { IA.scroll -= input.wheel * 40 * s; IA.siguiendo = false; }
    if (input.pointer.down && Math.abs(input.drag.y) > 0) { IA.scroll -= input.drag.y; IA.siguiendo = false; }
  }
  if (IA.siguiendo) IA.scroll = maxScroll;
  IA.scroll = Math.max(0, Math.min(maxScroll, IA.scroll));
  if (IA.scroll >= maxScroll - 2) IA.siguiendo = true;

  let fy = areaY - IA.scroll;
  for (const f of filas) {
    const fh = altoFila(f);
    if (fy + fh >= areaY && fy <= areaY + areaH - 2) {
      const m = f.mi !== undefined ? IA.mensajes[f.mi] : null;
      const ent = m ? A.ease.outBack(A.progress(m.t, 0.35)) : 1;
      const desliz = (1 - ent) * 30 * s;
      if (f.tipo === "usuario") {
        const tw = Math.min(cw * 0.85, (f.t.length + 2) * chw);
        rrect(x0 + pw - 16 * s - tw + desliz, fy, tw, lh, 6 * s, conAlfa(COL.acento, 0.9 * ent));
        ui.text(f.t, x0 + pw - 16 * s - tw + chw + desliz, fy + 2 * s, { size, color: [0.12, 0.05, 0] });
      } else if (f.tipo === "ia") {
        ui.text(f.t, cx - desliz, fy + 2 * s, { size, color: f.error ? [1, 0.6, 0.6] : COL.texto });
      } else if (f.tipo === "codigo") {
        ui.rect(cx, fy, cw, lh, [0.06, 0.06, 0.09]);
        let col = 0;
        for (const tk of tokens(f.t)) { ui.text(tk.t, cx + 8 * s + col * chw, fy + 2 * s, { size, color: tk.c }); col += tk.t.length; }
      } else if (f.tipo === "botones") {
        if (fy + fh <= areaY + areaH) {
          if (boton("Insertar en el código", cx, fy + 6 * s, 200 * s, 32 * s, { fondo: COL.verde, color: [0.03, 0.15, 0.06], size: 12 * s, id: "ins" + f.mi + fy })) {
            if (doc) { insertarEnCodigo(f.codigo + "\n"); IA.abierto = false; confeti(W / 2, H / 2); }
            else aviso("Abre un proyecto primero", COL.rojo);
          }
          if (boton("Copiar", cx + 210 * s, fy + 6 * s, 90 * s, 32 * s, { size: 12 * s, id: "cop" + f.mi + fy })) { portapapeles(f.codigo); aviso("Copiado"); }
        }
      } else if (f.tipo === "ayuda") {
        ui.text(f.t, cx, fy + 2 * s, { size: ajustar(f.t, size, cw), color: f.t.startsWith("•") ? COL.azul : COL.tenue });
      } else if (f.tipo === "pensando") {
        cargando(cx + 20 * s, fy + 20 * s, 12 * s, COL.azul);
        ui.text("Pensando" + ".".repeat(1 + Math.floor(nioro.time * 3) % 3), cx + 44 * s, fy + 12 * s, { size, color: COL.tenue });
      }
    }
    fy += fh;
  }
  // Tapar lo que se sale del area
  ui.rect(x0, areaY - 8 * s, pw, 8 * s, COL.panel);
  ui.rect(x0, areaY + areaH, pw, 8 * s, COL.panel);

  // Opciones y entrada
  let yy = areaY + areaH + 10 * s;
  const chip = (txt, on, xx, ww) => boton((on ? "✓ " : "") + txt, xx, yy, ww, chipsH - 6 * s,
                                          { fondo: on ? COL.azul : COL.panel2, size: 11 * s, id: "chip" + txt });
  if (chip("Enviar mi código", IA.conCodigo, cx, 160 * s)) IA.conCodigo = !IA.conCodigo;
  if (chip("Borrar chat", false, cx + 170 * s, 120 * s)) { IA.mensajes = []; guardarChat(); }
  yy += chipsH;
  campo("chat", cx, yy, cw - 100 * s, entradaH - 6 * s, IA.estado === "pensando" ? "Pensando..." : "Escribe tu pregunta...");
  const enviar = boton("Enviar", cx + cw - 90 * s, yy, 90 * s, entradaH - 6 * s, { fondo: COL.acento, color: [0.12, 0.05, 0], id: "iaEnviar" });
  if ((enviar || IA.enviarAhora) && campos.chat.trim() && IA.estado !== "pensando") {
    const q = campos.chat.trim();
    campos.chat = "";
    preguntarIA(q);
  }
  IA.enviarAhora = false;
  if (IA.estado === "hablando" && IA.mensajes.length && IA.mensajes[IA.mensajes.length - 1].revelado >= IA.mensajes[IA.mensajes.length - 1].texto.length)
    IA.estado = "reposo";
}
