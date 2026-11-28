#include "nioro/script/ScriptEngine.h"

#include <cmath>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <unordered_map>

#include "quickjs.h"

#include "nioro/Engine.h"
#include "nioro/android/ApkBuilder.h"
#include "nioro/core/FileSystem.h"
#include "nioro/core/Log.h"

namespace nioro {

namespace {

// API de alto nivel para los juegos. Se ejecuta antes que main.js.
// Las funciones nativas viven en el objeto oculto __n.
const char* kPrelude = R"JS(
"use strict";
(function (g) {
  const n = g.__n;
  delete g.__n;

  const toMaterialId = (m) => {
    if (typeof m === "number") return m | 0;
    const id = n.findMaterial(String(m));
    if (id < 0) { n.log(1, "Material no encontrado: " + m); return 0; }
    return id;
  };
  const arr3 = (a, d) => (a === undefined ? d : a);
  const toColor = (c) => {
    c = c || [1, 1, 1, 1];
    return [c[0], c[1], c[2], c[3] === undefined ? 1 : c[3]];
  };
  const idOf = (e) => (e && typeof e === "object" ? e.id : e);

  // ---------------------------------------------------------------- Entidades
  class Vec3Proxy {
    constructor(id, kind) { this._id = id; this._k = kind; }
    get x() { return n.get(this._id, this._k, 0); }
    get y() { return n.get(this._id, this._k, 1); }
    get z() { return n.get(this._id, this._k, 2); }
    set x(v) { n.setComp(this._id, this._k, 0, v); }
    set y(v) { n.setComp(this._id, this._k, 1, v); }
    set z(v) { n.setComp(this._id, this._k, 2, v); }
    set(x, y, z) { n.set(this._id, this._k, x, y, z); return this; }
    toArray() { return [this.x, this.y, this.z]; }
  }

  class BodyVelocity {
    constructor(id) { this._id = id; }
    get x() { return n.bodyGet(this._id, 0); }
    get y() { return n.bodyGet(this._id, 1); }
    get z() { return n.bodyGet(this._id, 2); }
    set x(v) { n.bodySet(this._id, 0, v); }
    set y(v) { n.bodySet(this._id, 1, v); }
    set z(v) { n.bodySet(this._id, 2, v); }
    set(x, y, z) { n.bodySet(this._id, 4, x, y, z || 0); return this; }
  }

  class Body {
    constructor(id) { this._id = id; this.velocity = new BodyVelocity(id); }
    get onGround() { return !!n.bodyGet(this._id, 3); }
    // Empujon instantaneo (se divide por la masa).
    impulse(x, y, z) { n.bodySet(this._id, 5, x, y, z || 0); return this; }
    remove() { n.bodyRemove(this._id); }
  }

  const registry = new Map();       // id -> Entity
  const collideHandlers = new Map(); // id -> [fn]

  class Entity {
    constructor(id) {
      this.id = id;
      this.position = new Vec3Proxy(id, 0);
      this.rotation = new Vec3Proxy(id, 1);
      this.scale = new Vec3Proxy(id, 2);
      this.color = new Vec3Proxy(id, 3);
      this.body = null;
    }
    setPosition(x, y, z) { n.set(this.id, 0, x, y, z); return this; }
    setRotation(x, y, z) { n.set(this.id, 1, x, y, z); return this; }
    setScale(x, y, z) {
      if (y === undefined) { y = x; z = x; }
      n.set(this.id, 2, x, y, z === undefined ? 1 : z); return this;
    }
    setColor(r, g, b) { n.set(this.id, 3, r, g, b); return this; }
    setMaterial(m) { n.setMaterial(this.id, toMaterialId(m)); return this; }
    get material() { return n.getMaterial(this.id); }
    set material(m) { this.setMaterial(m); }
    get visible() { return n.getVisible(this.id); }
    set visible(v) { n.setVisible(this.id, !!v); }
    get alive() { return n.alive(this.id); }
    get unlit() { return n.getUnlit(this.id); }
    set unlit(v) { n.setUnlit(this.id, !!v); }
    get alpha() { return n.getAlpha(this.id); }
    set alpha(v) { n.setAlpha(this.id, v); }
    // Imagen PNG de la carpeta del juego. pixelArt=false la suaviza.
    setImage(name, pixelArt) { n.setImage(this.id, String(name || ""), pixelArt !== false); return this; }
    // Cuadro de una hoja de sprites: columna, fila, columnas, filas.
    setFrame(col, row, cols, rows) {
      n.setUV(this.id, col / cols, row / rows, 1 / cols, 1 / rows); return this;
    }
    // Fisica: { mass, static, bounce, friction, trigger, kinematic, shape, size, lockZ, gravityScale }
    addBody(opts) { n.bodyAdd(this.id, opts || {}); this.body = new Body(this.id); return this.body; }
    onCollide(fn) {
      if (!collideHandlers.has(this.id)) collideHandlers.set(this.id, []);
      collideHandlers.get(this.id).push(fn);
      return this;
    }
    destroy() {
      n.destroy(this.id);
      registry.delete(this.id);
      collideHandlers.delete(this.id);
      this.body = null;
    }
    distanceTo(o) {
      const dx = this.position.x - o.position.x, dy = this.position.y - o.position.y,
            dz = this.position.z - o.position.z;
      return Math.sqrt(dx * dx + dy * dy + dz * dz);
    }
  }

  // ---------------------------------------------------------------- Escena
  const scene = {
    create(mesh, opts) {
      opts = opts || {};
      mesh = String(mesh || "cube");
      const sprite = mesh === "sprite" || mesh === "imagen";
      const id = n.create(sprite ? "quad" : mesh);
      if (id < 0) throw new Error("Forma desconocida: " + mesh);
      const e = new Entity(id);
      registry.set(id, e);
      if (opts.position) e.setPosition(...opts.position);
      if (opts.rotation) e.setRotation(...opts.rotation);
      if (opts.scale !== undefined) {
        if (typeof opts.scale === "number") e.setScale(opts.scale);
        else e.setScale(...opts.scale);
      }
      if (opts.color) e.setColor(...opts.color);
      if (opts.material !== undefined) e.setMaterial(opts.material);
      if (opts.angle !== undefined) n.setArc(id, opts.angle);
      if (opts.unlit || (sprite && opts.unlit !== false)) n.setUnlit(id, true);
      if (opts.image) e.setImage(opts.image, opts.pixelArt);
      if (opts.frame) e.setFrame(...opts.frame);
      if (opts.alpha !== undefined) e.alpha = opts.alpha;
      if (opts.visible === false) e.visible = false;
      if (opts.body) e.addBody(opts.body === true ? {} : opts.body);
      return e;
    },
    entity(id) { return registry.get(id) || null; },
    clear() {
      n.clear();
      registry.clear();
      collideHandlers.clear();
    },
    get count() { return n.count(); },
    camera: {
      set(position, target, fov) {
        const p = arr3(position, [0, 2, 6]), t = arr3(target, [0, 0, 0]);
        n.camera3D();
        n.camera(p[0], p[1], p[2], t[0], t[1], t[2], fov === undefined ? -1 : fov);
      },
      // Camara 2D: mira al plano XY. height = unidades visibles en vertical.
      set2D(x, y, height) { n.camera2D(x || 0, y || 0, height || 10); },
    },
    light: {
      set(direction, color, intensity) {
        const d = arr3(direction, [-0.4, -1, -0.35]), c = arr3(color, [1, 0.96, 0.9]);
        n.light(d[0], d[1], d[2], c[0], c[1], c[2], intensity === undefined ? 3 : intensity);
      },
    },
    environment: {
      sky(top, horizon, ground) {
        n.sky(...arr3(top, [0.18, 0.36, 0.75]), ...arr3(horizon, [0.7, 0.8, 0.92]),
              ...arr3(ground, [0.25, 0.23, 0.21]));
      },
      fog(density) { n.env(0, density); },
      background(c) { if (c) n.background(c[0], c[1], c[2]); else n.background(); },
      ambient(v) { n.env(1, v); },
      exposure(v) { n.env(2, v); },
    },
  };

  const materials = {
    get count() { return n.materialCount(); },
    find(q) { const id = n.findMaterial(String(q)); return id < 0 ? null : id; },
    name(id) { return n.materialName(id | 0); },
    search(q, limit) { return n.searchMaterials(String(q), limit === undefined ? 50 : limit); },
    random() { return Math.floor(Math.random() * n.materialCount()); },
  };

  // ---------------------------------------------------------------- Entrada
  const watchedKeys = {};
  let touchesNow = [], touchesNew = [], prevIds = new Set();
  let pointerWasDown = false, pointerTapped = false, lastPx = 0, lastPy = 0, dPx = 0, dPy = 0;
  const input = {
    key(name) { return n.key(String(name)); },
    keyPressed(name) {
      name = String(name);
      if (!(name in watchedKeys)) watchedKeys[name] = n.key(name);
      return n.key(name) && !watchedKeys[name];
    },
    get pointer() { return { x: n.pointer(0), y: n.pointer(1), down: n.pointer(2) > 0 }; },
    get tapped() { return pointerTapped; },
    // Todos los dedos: [{id, x, y}]. newTouches = los que empezaron en este frame.
    get touches() { return touchesNow; },
    get newTouches() { return touchesNew; },
    // Cuanto se movio el dedo / raton desde el frame anterior (para arrastrar).
    get drag() { return { x: dPx, y: dPy }; },
    // Texto escrito en este frame y teclas pulsadas (con repeticion): para editores.
    get text() { return n.typed(); },
    get keyEvents() { return n.keyEvents(); },
    get wheel() { return n.wheel(); },
  };
  const inRect = (t, x, y, w, h) => t.x >= x && t.x <= x + w && t.y >= y && t.y <= y + h;

  // ---------------------------------------------------------------- Interfaz
  const ALIGN = { left: 0, center: 1, right: 2 };
  const sticks = {};
  // grosor de la fuente lineal por nombre
  const WEIGHT = { fina: 0.32, thin: 0.32, ligera: 0.45, light: 0.45, normal: 0.62, regular: 0.62, media: 0.8, negrita: 1.0, bold: 1.0 };
  const ui = {
    // o.font: "pixel" (por defecto) o la fuente lineal: "fina", "ligera", "normal", "media", "negrita"
    // (o un numero = grosor). o.spacing = separacion extra entre letras (pixeles de fuente).
    text(t, x, y, o) {
      o = o || {};
      const c = toColor(o.color);
      const f = o.font, w = typeof f === "number" ? f : WEIGHT[f];
      if (w !== undefined) {
        n.uiTextLine(String(t), x, y, o.size || 24, c[0], c[1], c[2], c[3], ALIGN[o.align] || 0, w, o.spacing || 0);
        return;
      }
      n.uiText(String(t), x, y, o.size || 24, c[0], c[1], c[2], c[3], ALIGN[o.align] || 0, !!o.shadow);
    },
    // Rectangulo con esquinas redondeadas. o = { border: grosor (solo el borde), color2: color de abajo (degradado) }
    roundRect(x, y, w, h, radius, color, o) {
      o = o || {};
      const c = toColor(color);
      const c2 = o.color2 ? toColor(o.color2) : [1, 1, 1, -1];
      n.uiRound(x, y, w, h, radius || 0, c[0], c[1], c[2], c[3], o.border || 0, c2[0], c2[1], c2[2], c2[3]);
    },
    // Anillo o arco. o = { value: 0..1 (cuanto se rellena), from: grados desde arriba (sentido del reloj) }
    ring(x, y, radius, thickness, color, o) {
      o = o || {};
      const c = toColor(color);
      const v = o.value === undefined ? 1 : Math.max(0, Math.min(1, o.value));
      if (v <= 0) return;
      n.uiRing(x, y, radius, thickness, c[0], c[1], c[2], c[3], (o.from || 0) * Math.PI / 180, v * Math.PI * 2);
    },
    // Linea con puntas redondas.
    line(x1, y1, x2, y2, width, color) {
      const c = toColor(color);
      n.uiLine(x1, y1, x2, y2, width || 2, c[0], c[1], c[2], c[3]);
    },
    // Triangulo relleno; round = esquinas redondeadas (pixeles).
    triangle(x1, y1, x2, y2, x3, y3, color, round) {
      const c = toColor(color);
      n.uiTri(x1, y1, x2, y2, x3, y3, c[0], c[1], c[2], c[3], round || 0);
    },
    // Halo de luz que se desvanece hacia fuera.
    glow(x, y, radius, color) {
      const c = toColor(color);
      n.uiGlow(x, y, radius, c[0], c[1], c[2], c[3]);
    },
    rect(x, y, w, h, color) {
      const c = toColor(color);
      n.uiRect(x, y, w, h, c[0], c[1], c[2], c[3]);
    },
    circle(x, y, r, color) {
      const c = toColor(color);
      n.uiCircle(x, y, r, c[0], c[1], c[2], c[3]);
    },
    // Imagen PNG. o = { color, frame: [col, row, cols, rows], smooth }
    image(name, x, y, w, h, o) {
      o = o || {};
      const c = toColor(o.color);
      let u0 = 0, v0 = 0, u1 = 1, v1 = 1;
      if (o.frame) {
        const [col, row, cols, rows] = o.frame;
        u0 = col / cols; v0 = row / rows; u1 = u0 + 1 / cols; v1 = v0 + 1 / rows;
      }
      n.uiImage(String(name), x, y, w, h, c[0], c[1], c[2], c[3], u0, v0, u1, v1, !o.smooth);
    },
    imageSize(name) { const s = n.imageSize(String(name)); return { width: s[0], height: s[1] }; },
    // Ancho de un texto. o = { font, spacing } igual que en ui.text (sin font = fuente de pixeles)
    textWidth(t, size, o) {
      const f = o && typeof o === "object" ? o.font : undefined, w = typeof f === "number" ? f : WEIGHT[f];
      if (w === undefined) return n.uiTextWidth(String(t), size || 24);
      return n.uiTextWidth(String(t), size || 24, (o && o.spacing) || 0, w);
    },
    // Boton: lo dibuja y devuelve true si lo tocaron en este frame (multitactil).
    button(t, x, y, w, h, o) {
      o = o || {};
      const pressed = touchesNow.some((p) => inRect(p, x, y, w, h));
      const bg = toColor(o.background || [1, 1, 1, 0.15]);
      ui.rect(x, y, w, h, pressed ? [bg[0], bg[1], bg[2], Math.min(1, bg[3] + 0.2)] : bg);
      if (o.image) ui.image(o.image, x + h * 0.15, y + h * 0.15, h * 0.7, h * 0.7);
      const size = o.size || h * 0.4;
      const tx = o.image ? x + h * 0.9 + (w - h * 0.9) / 2 : x + w / 2;
      ui.text(t, tx, y + (h - size) / 2, { size, color: o.color, align: "center", shadow: o.shadow });
      return touchesNew.some((p) => inRect(p, x, y, w, h));
    },
    // Joystick tactil. Devuelve {x, y, active}: x a la derecha, y hacia ARRIBA (-1..1).
    joystick(name, x, y, radius, o) {
      o = o || {};
      const s = sticks[name] || (sticks[name] = { touch: null });
      if (s.touch !== null && !touchesNow.some((t) => t.id === s.touch)) s.touch = null;
      if (s.touch === null) {
        const t = touchesNew.find((t) => Math.hypot(t.x - x, t.y - y) <= radius * 1.4);
        if (t) s.touch = t.id;
      }
      let jx = 0, jy = 0;
      if (s.touch !== null) {
        const t = touchesNow.find((t) => t.id === s.touch);
        jx = (t.x - x) / radius; jy = -(t.y - y) / radius;
        const l = Math.hypot(jx, jy);
        if (l > 1) { jx /= l; jy /= l; }
      }
      const base = toColor(o.color || [1, 1, 1, 0.18]);
      ui.circle(x, y, radius, base);
      ui.circle(x + jx * radius * 0.6, y - jy * radius * 0.6, radius * 0.45, [base[0], base[1], base[2], Math.min(1, base[3] * 2.5)]);
      return { x: jx, y: jy, active: s.touch !== null };
    },
  };

)JS"
R"JS(  // ---------------------------------------------------------------- Imagenes en codigo
  const hexColor = (c) => {
    if (Array.isArray(c)) return [c[0] * 255, c[1] * 255, c[2] * 255, (c[3] === undefined ? 1 : c[3]) * 255];
    let h = String(c).replace("#", "");
    if (h.length === 3) h = h.split("").map((x) => x + x).join("");
    const v = parseInt(h.slice(0, 6), 16);
    const a = h.length >= 8 ? parseInt(h.slice(6, 8), 16) : 255;
    return [(v >> 16) & 255, (v >> 8) & 255, v & 255, a];
  };
  const images = {
    // Pixel art escrito como texto. Cada letra es un color de la paleta; "." = transparente.
    // images.draw("pip", ["..aa..", ".abba."], { a: "#8b5a2b", b: "#f4d1a0" })
    draw(name, rows, palette, o) {
      o = o || {};
      const s = Math.max(1, o.scale | 0 || 1);
      const h = rows.length, w = Math.max(...rows.map((r) => r.length));
      const pal = {};
      for (const k in palette) pal[k] = hexColor(palette[k]);
      const px = new Array(w * s * h * s * 4).fill(0);
      for (let y = 0; y < h; ++y)
        for (let x = 0; x < w; ++x) {
          const c = pal[rows[y][x]];
          if (!c) continue;
          for (let dy = 0; dy < s; ++dy)
            for (let dx = 0; dx < s; ++dx) {
              const i = (((y * s + dy) * w * s) + x * s + dx) * 4;
              px[i] = c[0]; px[i + 1] = c[1]; px[i + 2] = c[2]; px[i + 3] = c[3];
            }
        }
      n.imageCreate(String(name), w * s, h * s, px, !!o.smooth);
      return name;
    },
    // Imagen a partir de una funcion (x, y) => [r, g, b, a] (0..1). Para degradados, ruido, etc.
    generate(name, w, h, fn, o) {
      o = o || {};
      const px = new Array(w * h * 4);
      for (let y = 0; y < h; ++y)
        for (let x = 0; x < w; ++x) {
          const c = fn(x, y) || [0, 0, 0, 0];
          const i = (y * w + x) * 4;
          px[i] = c[0] * 255; px[i + 1] = c[1] * 255; px[i + 2] = c[2] * 255; px[i + 3] = (c[3] === undefined ? 1 : c[3]) * 255;
        }
      n.imageCreate(String(name), w, h, px, o.smooth !== false);
      return name;
    },
    size(name) { const s = n.imageSize(String(name)); return { width: s[0], height: s[1] }; },
  };

  // ---------------------------------------------------------------- Guardado
  let saveData = null;
  const loadData = () => {
    if (saveData === null) {
      try { saveData = JSON.parse(n.loadSave() || "{}") || {}; } catch (e) { saveData = {}; }
    }
    return saveData;
  };
  const storage = {
    get(key, def) { const d = loadData(); return key in d ? d[key] : def; },
    set(key, value) { loadData()[key] = value; n.writeSave(JSON.stringify(saveData)); },
    remove(key) { delete loadData()[key]; n.writeSave(JSON.stringify(saveData)); },
  };

  // ---------------------------------------------------------------- Audio
  const audio = {
    // play("salto") efecto listo | play("mi_sonido.wav") archivo | play({wave, freq, ...}) a medida
    play(what, o) {
      o = o || {};
      return n.sfx(typeof what === "string" ? what : what, o.volume === undefined ? 1 : o.volume,
                   o.pitch === undefined ? 1 : o.pitch, o.pan || 0, !!o.loop);
    },
    stop(voice) { n.stopSound(voice); },
    // music({bpm, steps, tracks:[{notes, wave, volume}]}) o music("cancion.wav")
    music(def, o) { o = o || {}; return n.music(def, o.volume === undefined ? 0.5 : o.volume); },
    stopMusic() { n.stopMusic(); },
    volume(v) { n.volume(v); },
    get presets() { return n.sfxNames(); },
  };

  // ---------------------------------------------------------------- Particulas
  const fixOpts = (o) => {
    o = Object.assign({}, o || {});
    if (o.position && typeof o.position === "object" && !Array.isArray(o.position)) {
      const p = o.position;
      o.position = p.toArray ? p.toArray() : [p.x, p.y, p.z || 0];
    }
    if (o.follow !== undefined) o.follow = idOf(o.follow);
    return o;
  };
  class Emitter {
    constructor(id) { this.id = id; }
    setPosition(x, y, z) { n.emitterSet(this.id, 0, x, y, z || 0); return this; }
    start() { n.emitterSet(this.id, 1, true); return this; }
    stop() { n.emitterSet(this.id, 1, false); return this; }
    remove() { n.emitterSet(this.id, 2); }
  }
  const particles = {
    // burst({position, count, color, colorEnd, size, sizeEnd, speed, spread, life, gravity, shape, additive, flat})
    burst(o) { n.burst(fixOpts(o)); },
    // emitter({...lo mismo, rate, follow: entidad, offset})
    emitter(o) { return new Emitter(n.emitter(fixOpts(o))); },
  };

  // ---------------------------------------------------------------- Fisica
  const physics = {
    gravity(x, y, z) { n.gravity(x || 0, y === undefined ? -9.8 : y, z || 0); },
    add(entity, opts) { return entity.addBody(opts); },
    remove(entity) { n.bodyRemove(idOf(entity)); if (entity.body) entity.body = null; },
    onCollide(entity, fn) { entity.onCollide(fn); },
    // Rayo: devuelve {entity, distance} o null.
    raycast(origin, dir, max) {
      const r = n.raycast(origin[0], origin[1], origin[2], dir[0], dir[1], dir[2], max || 100);
      return r ? { entity: registry.get(r[0]) || null, distance: r[1] } : null;
    },
  };

  // ---------------------------------------------------------------- Ciclo
  const startCbs = [], updateCbs = [];
  const nioro = {
    version: n.version(),
    onStart(fn) { startCbs.push(fn); },
    onUpdate(fn) { updateCbs.push(fn); },
    get time() { return n.time(); },
    get width() { return n.screen(0); },
    get height() { return n.screen(1); },
    log(...a) { n.log(0, a.map(String).join(" ")); },
    quit() { n.quit(); },
    // "android", "windows", "mac" o "linux"
    get platform() { return n.platform(); },
    // Ejecuta otro archivo .js del juego (para repartir el codigo en varios archivos).
    include(path) { return n.include(String(path)); },
    // Abre otro juego (carpeta relativa a la carpeta inicial de la app, o ruta completa).
    loadGame(path) { n.loadGame(String(path)); },
    // Vuelve al juego inicial (el menu). En PC: tecla Esc. En Android: boton Atras.
    back() { return n.back(); },
    get canGoBack() { return n.canGoBack(); },
    // ¿Existe este archivo? (ruta relativa a la carpeta inicial)
    exists(path) { return n.exists(String(path)); },
    // Lee un archivo de texto del juego (por ejemplo niveles en JSON).
    readText(path) { return n.readText(String(path)); },
  };

  g.__nioroStart = () => { for (const f of startCbs) f(); };
  // ---------------------------------------------------------------- Animaciones
  const PI2 = Math.PI * 2;
  const ease = {
    linear: (t) => t,
    inQuad: (t) => t * t,
    outQuad: (t) => 1 - (1 - t) * (1 - t),
    inOutQuad: (t) => (t < 0.5 ? 2 * t * t : 1 - Math.pow(-2 * t + 2, 2) / 2),
    outCubic: (t) => 1 - Math.pow(1 - t, 3),
    inOutCubic: (t) => (t < 0.5 ? 4 * t * t * t : 1 - Math.pow(-2 * t + 2, 3) / 2),
    outBack: (t) => { const c1 = 1.70158, c3 = c1 + 1; return 1 + c3 * Math.pow(t - 1, 3) + c1 * Math.pow(t - 1, 2); },
    inBack: (t) => { const c1 = 1.70158; return (c1 + 1) * t * t * t - c1 * t * t; },
    outElastic: (t) => (t === 0 || t === 1 ? t : Math.pow(2, -10 * t) * Math.sin((t * 10 - 0.75) * (PI2 / 3)) + 1),
    outBounce: (t) => {
      const n = 7.5625, d = 2.75;
      if (t < 1 / d) return n * t * t;
      if (t < 2 / d) return n * (t -= 1.5 / d) * t + 0.75;
      if (t < 2.5 / d) return n * (t -= 2.25 / d) * t + 0.9375;
      return n * (t -= 2.625 / d) * t + 0.984375;
    },
  };
  let animDt = 1 / 60;
  const springs = new Map(), tweens = [];
  const anim = {
    ease,
    // Valor que sigue al objetivo con un resorte (rebota un poco). id = nombre unico.
    spring(id, target, o) {
      o = o || {};
      let s = springs.get(id);
      if (!s) { s = { x: o.from === undefined ? target : o.from, v: 0 }; springs.set(id, s); }
      const k = o.stiffness || 220, c = o.damping || 18;
      const steps = Math.max(1, Math.ceil(animDt / 0.008)), h = animDt / steps;
      for (let i = 0; i < steps; ++i) { s.v += (-k * (s.x - target) - c * s.v) * h; s.x += s.v * h; }
      return s.x;
    },
    // Valor que se acerca suavemente (sin rebote). speed = cuanto de rapido (1/s).
    approach(id, target, speed, from) {
      let s = springs.get(id);
      if (!s) { s = { x: from === undefined ? target : from, v: 0 }; springs.set(id, s); }
      s.x += (target - s.x) * Math.min(1, animDt * (speed || 10));
      return s.x;
    },
    reset(id) { springs.delete(id); },
    // Mueve propiedades de un objeto: anim.tween(obj, { x: 5, alpha: 0 }, 0.5, "outBack", alListo)
    tween(obj, props, duration, easing, done) {
      const from = {};
      for (const k in props) from[k] = obj[k];
      tweens.push({ obj, props, from, t: 0, d: Math.max(0.001, duration || 0.3), e: ease[easing] || ease.outCubic, done });
    },
    // Ondas utiles: 0..1
    pulse(speed, phase) { return 0.5 + 0.5 * Math.sin((n.time() * (speed || 1) + (phase || 0)) * PI2); },
    wave(speed, amplitude, phase) { return Math.sin((n.time() * (speed || 1) + (phase || 0)) * PI2) * (amplitude === undefined ? 1 : amplitude); },
    // Progreso 0..1 de algo que empezo en "inicio" y dura "duracion" (con retraso opcional).
    progress(inicio, duracion, retraso) { return Math.max(0, Math.min(1, (n.time() - inicio - (retraso || 0)) / duracion)); },
    lerp(a, b, t) { return a + (b - a) * t; },
    mixColor(a, b, t) { return a.map((v, i) => v + ((b[i] === undefined ? 1 : b[i]) - v) * t); },
  };
  g.anim = anim;

  // ---------------------------------------------------------------- Internet
  const pendientes = new Map();
  const net = {
    // net.request({ url, method, headers: {...}, body, timeout }) -> Promise<{ status, body, error }>
    request(o) {
      return new Promise((resolve) => {
        const id = n.httpStart(o || {});
        if (id < 0) resolve({ status: 0, body: "", error: "URL no valida" });
        else pendientes.set(id, resolve);
      });
    },
    get pending() { return pendientes.size; },
  };
  g.net = net;

  g.__nioroUpdate = (dt) => {
    animDt = dt;
    for (let i = tweens.length - 1; i >= 0; --i) {
      const tw = tweens[i];
      tw.t += dt;
      const k = tw.e(Math.min(1, tw.t / tw.d));
      for (const p in tw.props) tw.obj[p] = tw.from[p] + (tw.props[p] - tw.from[p]) * k;
      if (tw.t >= tw.d) { tweens.splice(i, 1); if (tw.done) tw.done(); }
    }
    if (pendientes.size) {
      for (const r of n.httpPoll()) {
        const res = pendientes.get(r.id);
        pendientes.delete(r.id);
        if (res) res({ status: r.status, body: r.body, error: r.error });
      }
    }
    // Toques
    touchesNow = n.touches();
    touchesNew = touchesNow.filter((t) => !prevIds.has(t.id));
    prevIds = new Set(touchesNow.map((t) => t.id));
    const down = n.pointer(2) > 0;
    const px = n.pointer(0), py = n.pointer(1);
    dPx = pointerWasDown && down ? px - lastPx : 0;
    dPy = pointerWasDown && down ? py - lastPy : 0;
    lastPx = px; lastPy = py;
    pointerTapped = down && !pointerWasDown;
    pointerWasDown = down;
    // Choques de la fisica
    const c = n.contacts();
    for (let i = 0; i < c.length; i += 2) {
      const a = c[i], b = c[i + 1];
      const ha = collideHandlers.get(a), hb = collideHandlers.get(b);
      if (ha) for (const f of ha) f(registry.get(b) || null);
      if (hb) for (const f of hb) f(registry.get(a) || null);
    }
    for (const f of updateCbs) f(dt);
    if (g.biblioteca) g.biblioteca._paso(dt);
    for (const k in watchedKeys) watchedKeys[k] = n.key(k);
  };

  const say = (level) => (...a) => n.log(level, a.map((x) => (typeof x === "object" ? JSON.stringify(x) : String(x))).join(" "));
  g.console = { log: say(0), info: say(0), warn: say(1), error: say(2) };
  // Archivos del dispositivo (rutas completas). Pensado para el editor y herramientas.
  const files = {
    get projectsDir() { return n.projectsDir(); },
    list(path) { return n.fsList(String(path)); },
    read(path) { return n.fsRead(String(path)); },
    write(path, text) { return n.fsWrite(String(path), String(text)); },
    mkdir(path) { return n.fsMkdir(String(path)); },
    remove(path) { return n.fsRemove(String(path)); },
    rename(from, to) { return n.fsRename(String(from), String(to)); },
    exists(path) { return n.fsExists(String(path)); },
  };
  const system = {
    get clipboard() { return n.clipGet(); },
    set clipboard(t) { n.clipSet(String(t)); },
    exportProject(dir, name) { return n.exportProject(String(dir), String(name)); },
    // Compila un APK de Android del proyecto (sin Android Studio). Devuelve ruta o "ERROR: ...".
    buildApk(dir, name, id) { return n.buildApk(String(dir), String(name), String(id || "")); },
    open(path) { return n.openPath(String(path)); },
    get lastError() { return n.lastError(); },
    clearError() { n.clearError(); },
  };
  Object.assign(g, { nioro, scene, materials, input, ui, storage, audio, particles, physics, images, files, system, Entity });
})(globalThis);
)JS";

#include "Biblioteca.inc"

Engine* engineOf(JSContext* ctx) { return static_cast<Engine*>(JS_GetContextOpaque(ctx)); }

double num(JSContext* ctx, JSValueConst v, double def = 0) {
    double d = def;
    if (JS_IsUndefined(v)) return def;
    JS_ToFloat64(ctx, &d, v);
    return d;
}
int integer(JSContext* ctx, JSValueConst v) { return static_cast<int>(num(ctx, v, -1)); }

std::string str(JSContext* ctx, JSValueConst v) {
    const char* c = JS_ToCString(ctx, v);
    std::string s = c ? c : "";
    if (c) JS_FreeCString(ctx, c);
    return s;
}

#define ARG(i) (argc > (i) ? argv[i] : JS_UNDEFINED)
#define NATIVE(name) JSValue name(JSContext* ctx, JSValueConst, int argc, JSValueConst* argv)

Vec3* vecOf(Entity* e, int kind) {
    switch (kind) {
        case 0: return &e->position;
        case 1: return &e->rotation;
        case 2: return &e->scale;
        case 3: return &e->tint;
        default: return nullptr;
    }
}

NATIVE(n_log) {
    int level = integer(ctx, ARG(0));
    std::string msg = str(ctx, ARG(1));
    logMessage(level == 2 ? LogLevel::Error : level == 1 ? LogLevel::Warn : LogLevel::Info, msg);
    return JS_UNDEFINED;
}

NATIVE(n_version) {
    (void)argc; (void)argv;
    return JS_NewString(ctx, kEngineVersion);
}

NATIVE(n_create) {
    MeshType t;
    if (!meshTypeFromName(str(ctx, ARG(0)), t)) return JS_NewInt32(ctx, -1);
    return JS_NewInt32(ctx, engineOf(ctx)->scene().create(t));
}

NATIVE(n_destroy) {
    Engine* en = engineOf(ctx);
    int id = integer(ctx, ARG(0));
    en->physics().removeEntity(id);
    en->particles().removeEmittersFollowing(id);
    en->scene().destroy(id);
    return JS_UNDEFINED;
}

NATIVE(n_alive) {
    return JS_NewBool(ctx, engineOf(ctx)->scene().get(integer(ctx, ARG(0))) != nullptr);
}

NATIVE(n_clear) {
    (void)argc; (void)argv;
    engineOf(ctx)->scene().clear();
    engineOf(ctx)->physics().clear();
    engineOf(ctx)->particles().clear();
    return JS_UNDEFINED;
}

NATIVE(n_count) {
    (void)argc; (void)argv;
    return JS_NewInt32(ctx, static_cast<int>(engineOf(ctx)->scene().aliveCount()));
}

NATIVE(n_set) {
    Entity* e = engineOf(ctx)->scene().get(integer(ctx, ARG(0)));
    if (!e) return JS_UNDEFINED;
    if (Vec3* v = vecOf(e, integer(ctx, ARG(1))))
        *v = Vec3(static_cast<float>(num(ctx, ARG(2))), static_cast<float>(num(ctx, ARG(3))),
                  static_cast<float>(num(ctx, ARG(4))));
    return JS_UNDEFINED;
}

NATIVE(n_setComp) {
    Entity* e = engineOf(ctx)->scene().get(integer(ctx, ARG(0)));
    if (!e) return JS_UNDEFINED;
    Vec3* v = vecOf(e, integer(ctx, ARG(1)));
    int c = integer(ctx, ARG(2));
    float val = static_cast<float>(num(ctx, ARG(3)));
    if (v) {
        if (c == 0) v->x = val;
        else if (c == 1) v->y = val;
        else if (c == 2) v->z = val;
    }
    return JS_UNDEFINED;
}

NATIVE(n_get) {
    Entity* e = engineOf(ctx)->scene().get(integer(ctx, ARG(0)));
    if (!e) return JS_NewFloat64(ctx, 0);
    Vec3* v = vecOf(e, integer(ctx, ARG(1)));
    int c = integer(ctx, ARG(2));
    if (!v) return JS_NewFloat64(ctx, 0);
    return JS_NewFloat64(ctx, c == 0 ? v->x : c == 1 ? v->y : v->z);
}

NATIVE(n_setMaterial) {
    Entity* e = engineOf(ctx)->scene().get(integer(ctx, ARG(0)));
    if (e) {
        int id = integer(ctx, ARG(1));
        uint32_t count = engineOf(ctx)->materials().count();
        e->material = (id >= 0 && static_cast<uint32_t>(id) < count) ? static_cast<uint32_t>(id) : 0;
    }
    return JS_UNDEFINED;
}

NATIVE(n_getMaterial) {
    Entity* e = engineOf(ctx)->scene().get(integer(ctx, ARG(0)));
    return JS_NewInt32(ctx, e ? static_cast<int>(e->material) : -1);
}

NATIVE(n_setVisible) {
    Entity* e = engineOf(ctx)->scene().get(integer(ctx, ARG(0)));
    if (e) e->visible = JS_ToBool(ctx, ARG(1));
    return JS_UNDEFINED;
}

NATIVE(n_getVisible) {
    Entity* e = engineOf(ctx)->scene().get(integer(ctx, ARG(0)));
    return JS_NewBool(ctx, e && e->visible);
}

NATIVE(n_camera) {
    Camera& c = engineOf(ctx)->scene().camera;
    c.position = Vec3(static_cast<float>(num(ctx, ARG(0))), static_cast<float>(num(ctx, ARG(1))),
                      static_cast<float>(num(ctx, ARG(2))));
    c.target = Vec3(static_cast<float>(num(ctx, ARG(3))), static_cast<float>(num(ctx, ARG(4))),
                    static_cast<float>(num(ctx, ARG(5))));
    double fov = num(ctx, ARG(6), -1);
    if (fov > 1 && fov < 179) c.fovDegrees = static_cast<float>(fov);
    return JS_UNDEFINED;
}

NATIVE(n_light) {
    Light& l = engineOf(ctx)->scene().light;
    l.direction = Vec3(static_cast<float>(num(ctx, ARG(0))), static_cast<float>(num(ctx, ARG(1))),
                       static_cast<float>(num(ctx, ARG(2))));
    l.color = Vec3(static_cast<float>(num(ctx, ARG(3), 1)), static_cast<float>(num(ctx, ARG(4), 1)),
                   static_cast<float>(num(ctx, ARG(5), 1)));
    l.intensity = static_cast<float>(num(ctx, ARG(6), 3));
    return JS_UNDEFINED;
}

NATIVE(n_sky) {
    Environment& e = engineOf(ctx)->scene().environment;
    auto v = [&](int i) { return Vec3(static_cast<float>(num(ctx, ARG(i))), static_cast<float>(num(ctx, ARG(i + 1))),
                                      static_cast<float>(num(ctx, ARG(i + 2)))); };
    e.skyTop = v(0);
    e.skyHorizon = v(3);
    e.ground = v(6);
    return JS_UNDEFINED;
}

NATIVE(n_env) {
    Environment& e = engineOf(ctx)->scene().environment;
    int which = integer(ctx, ARG(0));
    float val = static_cast<float>(num(ctx, ARG(1)));
    if (which == 0) e.fogDensity = val;
    else if (which == 1) e.ambient = val;
    else if (which == 2) e.exposure = val;
    return JS_UNDEFINED;
}

NATIVE(n_materialCount) {
    (void)argc; (void)argv;
    return JS_NewInt32(ctx, static_cast<int>(engineOf(ctx)->materials().count()));
}

NATIVE(n_findMaterial) {
    auto id = engineOf(ctx)->materials().find(str(ctx, ARG(0)));
    return JS_NewInt32(ctx, id ? static_cast<int>(*id) : -1);
}

NATIVE(n_materialName) {
    int id = integer(ctx, ARG(0));
    if (id < 0) id = 0;
    return JS_NewString(ctx, engineOf(ctx)->materials().name(static_cast<uint32_t>(id)).c_str());
}

NATIVE(n_searchMaterials) {
    int limit = integer(ctx, ARG(1));
    if (limit <= 0) limit = 50;
    auto ids = engineOf(ctx)->materials().search(str(ctx, ARG(0)), static_cast<size_t>(limit));
    JSValue arr = JS_NewArray(ctx);
    for (size_t i = 0; i < ids.size(); ++i)
        JS_SetPropertyUint32(ctx, arr, static_cast<uint32_t>(i), JS_NewInt32(ctx, static_cast<int>(ids[i])));
    return arr;
}

NATIVE(n_key) { return JS_NewBool(ctx, engineOf(ctx)->input().key(str(ctx, ARG(0)))); }

NATIVE(n_pointer) {
    const Input& in = engineOf(ctx)->input();
    int which = integer(ctx, ARG(0));
    double v = which == 0 ? in.pointerX : which == 1 ? in.pointerY : (in.pointerDown ? 1 : 0);
    return JS_NewFloat64(ctx, v);
}

NATIVE(n_time) {
    (void)argc; (void)argv;
    return JS_NewFloat64(ctx, engineOf(ctx)->time());
}

NATIVE(n_screen) {
    Engine* e = engineOf(ctx);
    return JS_NewInt32(ctx, integer(ctx, ARG(0)) == 0 ? e->width() : e->height());
}

NATIVE(n_setUnlit) {
    Entity* e = engineOf(ctx)->scene().get(integer(ctx, ARG(0)));
    if (e) e->unlit = JS_ToBool(ctx, ARG(1));
    return JS_UNDEFINED;
}

NATIVE(n_getUnlit) {
    Entity* e = engineOf(ctx)->scene().get(integer(ctx, ARG(0)));
    return JS_NewBool(ctx, e && e->unlit);
}

NATIVE(n_background) {
    Environment& env = engineOf(ctx)->scene().environment;
    if (JS_IsUndefined(ARG(0))) {
        env.solidBackground = false;
    } else {
        env.solidBackground = true;
        env.background = Vec3(static_cast<float>(num(ctx, ARG(0))), static_cast<float>(num(ctx, ARG(1))),
                              static_cast<float>(num(ctx, ARG(2))));
    }
    return JS_UNDEFINED;
}

NATIVE(n_setArc) {
    Entity* e = engineOf(ctx)->scene().get(integer(ctx, ARG(0)));
    if (e) e->arcDegrees = static_cast<float>(num(ctx, ARG(1), 90));
    return JS_UNDEFINED;
}

NATIVE(n_camera2D) {
    Camera& c = engineOf(ctx)->scene().camera;
    float x = static_cast<float>(num(ctx, ARG(0))), y = static_cast<float>(num(ctx, ARG(1)));
    c.orthographic = true;
    c.orthoHeight = static_cast<float>(num(ctx, ARG(2), 10));
    c.position = Vec3(x, y, 50);
    c.target = Vec3(x, y, 0);
    return JS_UNDEFINED;
}

NATIVE(n_camera3D) {
    (void)argc; (void)argv;
    engineOf(ctx)->scene().camera.orthographic = false;
    return JS_UNDEFINED;
}

NATIVE(n_uiRect) {
    Color c{static_cast<float>(num(ctx, ARG(4), 1)), static_cast<float>(num(ctx, ARG(5), 1)),
            static_cast<float>(num(ctx, ARG(6), 1)), static_cast<float>(num(ctx, ARG(7), 1))};
    engineOf(ctx)->overlay().rect(static_cast<float>(num(ctx, ARG(0))), static_cast<float>(num(ctx, ARG(1))),
                                  static_cast<float>(num(ctx, ARG(2))), static_cast<float>(num(ctx, ARG(3))), c);
    return JS_UNDEFINED;
}

NATIVE(n_uiText) {
    Color c{static_cast<float>(num(ctx, ARG(4), 1)), static_cast<float>(num(ctx, ARG(5), 1)),
            static_cast<float>(num(ctx, ARG(6), 1)), static_cast<float>(num(ctx, ARG(7), 1))};
    int align = static_cast<int>(num(ctx, ARG(8), 0));
    engineOf(ctx)->overlay().text(str(ctx, ARG(0)), static_cast<float>(num(ctx, ARG(1))),
                                  static_cast<float>(num(ctx, ARG(2))), static_cast<float>(num(ctx, ARG(3), 24)), c,
                                  static_cast<TextAlign>(align < 0 || align > 2 ? 0 : align),
                                  JS_ToBool(ctx, ARG(9)) > 0);
    return JS_UNDEFINED;
}

NATIVE(n_uiTextWidth) {
    float size = static_cast<float>(num(ctx, ARG(1), 24));
    if (argc > 3)
        return JS_NewFloat64(ctx, engineOf(ctx)->overlay().textWidth(str(ctx, ARG(0)), size, static_cast<float>(num(ctx, ARG(2), 0)),
                                                                   static_cast<float>(num(ctx, ARG(3), 0.62))));
    return JS_NewFloat64(ctx, engineOf(ctx)->overlay().textWidth(str(ctx, ARG(0)), size));
}

#define F(i, d) static_cast<float>(num(ctx, ARG(i), d))

// Formas suaves (estilo Nioro Box): tarjetas redondeadas, anillos, lineas, halos y fuente lineal.
NATIVE(n_uiRound) {  // x, y, w, h, radio, r, g, b, a, borde, r2, g2, b2, a2 (a2 < 0 = sin degradado)
    Color c{F(5, 1), F(6, 1), F(7, 1), F(8, 1)};
    Color c2{F(10, 1), F(11, 1), F(12, 1), F(13, -1)};
    engineOf(ctx)->overlay().roundRect(F(0, 0), F(1, 0), F(2, 0), F(3, 0), F(4, 0), c, F(9, 0), c2.a >= 0 ? &c2 : nullptr);
    return JS_UNDEFINED;
}

NATIVE(n_uiRing) {  // cx, cy, radio, grosor, r, g, b, a, inicio, barrido (radianes)
    Color c{F(4, 1), F(5, 1), F(6, 1), F(7, 1)};
    engineOf(ctx)->overlay().ring(F(0, 0), F(1, 0), F(2, 10), F(3, 2), c, F(8, 0), F(9, 6.2831853f));
    return JS_UNDEFINED;
}

NATIVE(n_uiLine) {  // x0, y0, x1, y1, ancho, r, g, b, a
    Color c{F(5, 1), F(6, 1), F(7, 1), F(8, 1)};
    engineOf(ctx)->overlay().line(F(0, 0), F(1, 0), F(2, 0), F(3, 0), F(4, 2), c);
    return JS_UNDEFINED;
}

NATIVE(n_uiTri) {  // x0, y0, x1, y1, x2, y2, r, g, b, a, redondeo
    Color c{F(6, 1), F(7, 1), F(8, 1), F(9, 1)};
    engineOf(ctx)->overlay().triangle(F(0, 0), F(1, 0), F(2, 0), F(3, 0), F(4, 0), F(5, 0), c, F(10, 0));
    return JS_UNDEFINED;
}

NATIVE(n_uiGlow) {  // cx, cy, radio, r, g, b, a
    Color c{F(3, 1), F(4, 1), F(5, 1), F(6, 1)};
    engineOf(ctx)->overlay().glow(F(0, 0), F(1, 0), F(2, 100), c);
    return JS_UNDEFINED;
}

NATIVE(n_uiTextLine) {  // texto, x, y, size, r, g, b, a, align, grosor, separacion
    Color c{F(4, 1), F(5, 1), F(6, 1), F(7, 1)};
    int align = static_cast<int>(num(ctx, ARG(8), 0));
    engineOf(ctx)->overlay().textLine(str(ctx, ARG(0)), F(1, 0), F(2, 0), F(3, 24), c,
                                      static_cast<TextAlign>(align < 0 || align > 2 ? 0 : align), F(9, 0.6f), F(10, 0));
    return JS_UNDEFINED;
}

#undef F

NATIVE(n_loadSave) {
    (void)argc; (void)argv;
    return JS_NewString(ctx, engineOf(ctx)->loadSave().c_str());
}

NATIVE(n_writeSave) { return JS_NewBool(ctx, engineOf(ctx)->writeSave(str(ctx, ARG(0)))); }


// ---------------------------------------------------------------------------
// Lectura de opciones desde objetos JS
// ---------------------------------------------------------------------------
double prop(JSContext* ctx, JSValueConst obj, const char* name, double def) {
    if (!JS_IsObject(obj)) return def;
    JSValue v = JS_GetPropertyStr(ctx, obj, name);
    double d = def;
    if (!JS_IsUndefined(v) && !JS_IsNull(v)) JS_ToFloat64(ctx, &d, v);
    JS_FreeValue(ctx, v);
    return d;
}
float propf(JSContext* ctx, JSValueConst obj, const char* name, float def) {
    return static_cast<float>(prop(ctx, obj, name, def));
}
bool has(JSContext* ctx, JSValueConst obj, const char* name) {
    if (!JS_IsObject(obj)) return false;
    JSValue v = JS_GetPropertyStr(ctx, obj, name);
    bool r = !JS_IsUndefined(v) && !JS_IsNull(v);
    JS_FreeValue(ctx, v);
    return r;
}
bool propBool(JSContext* ctx, JSValueConst obj, const char* name, bool def) {
    if (!has(ctx, obj, name)) return def;
    JSValue v = JS_GetPropertyStr(ctx, obj, name);
    bool b = JS_ToBool(ctx, v) > 0;
    JS_FreeValue(ctx, v);
    return b;
}
std::string propStr(JSContext* ctx, JSValueConst obj, const char* name, const std::string& def) {
    if (!has(ctx, obj, name)) return def;
    JSValue v = JS_GetPropertyStr(ctx, obj, name);
    std::string s = str(ctx, v);
    JS_FreeValue(ctx, v);
    return s;
}
Vec3 propVec(JSContext* ctx, JSValueConst obj, const char* name, const Vec3& def) {
    if (!has(ctx, obj, name)) return def;
    JSValue v = JS_GetPropertyStr(ctx, obj, name);
    Vec3 r = def;
    if (JS_IsNumber(v)) {
        double d;
        JS_ToFloat64(ctx, &d, v);
        r = Vec3(static_cast<float>(d));
    } else {
        float* c[3] = {&r.x, &r.y, &r.z};
        for (uint32_t i = 0; i < 3; ++i) {
            JSValue e = JS_GetPropertyUint32(ctx, v, i);
            double d;
            if (!JS_IsUndefined(e) && JS_ToFloat64(ctx, &d, e) == 0) *c[i] = static_cast<float>(d);
            JS_FreeValue(ctx, e);
        }
    }
    JS_FreeValue(ctx, v);
    return r;
}

int waveFromName(const std::string& w) {
    if (w == "square" || w == "cuadrada" || w == "0") return 0;
    if (w == "saw" || w == "sierra" || w == "1") return 1;
    if (w == "sine" || w == "seno" || w == "2") return 2;
    if (w == "noise" || w == "ruido" || w == "3") return 3;
    if (w == "triangle" || w == "triangulo" || w == "triángulo" || w == "4") return 4;
    return 0;
}

ParticleShape shapeFromName(const std::string& s) {
    if (s == "circle" || s == "circulo" || s == "círculo") return ParticleShape::Circle;
    if (s == "square" || s == "cuadrado") return ParticleShape::Square;
    if (s == "star" || s == "estrella") return ParticleShape::Star;
    if (s == "heart" || s == "corazon" || s == "corazón") return ParticleShape::Heart;
    if (s == "ring" || s == "anillo") return ParticleShape::Ring;
    return ParticleShape::Soft;
}

ParticleDesc particleDesc(JSContext* ctx, JSValueConst o) {
    ParticleDesc d;
    d.color = propVec(ctx, o, "color", d.color);
    d.colorEnd = propVec(ctx, o, "colorEnd", d.color);
    d.alpha = propf(ctx, o, "alpha", 1);
    d.alphaEnd = propf(ctx, o, "alphaEnd", 0);
    d.size = propf(ctx, o, "size", 0.15f);
    d.sizeEnd = propf(ctx, o, "sizeEnd", 0);
    d.life = propf(ctx, o, "life", 0.8f);
    d.lifeRandom = propf(ctx, o, "lifeRandom", 0.3f);
    d.speed = propf(ctx, o, "speed", 3);
    d.speedRandom = propf(ctx, o, "speedRandom", 0.5f);
    d.direction = propVec(ctx, o, "direction", d.direction);
    d.spread = propf(ctx, o, "spread", 1);
    d.gravity = propVec(ctx, o, "gravity", d.gravity);
    d.drag = propf(ctx, o, "drag", 0);
    d.spin = propf(ctx, o, "spin", 0);
    d.additive = propBool(ctx, o, "additive", true);
    d.flat2D = propBool(ctx, o, "flat", false);
    d.shape = shapeFromName(propStr(ctx, o, "shape", "soft"));
    d.area = propVec(ctx, o, "area", d.area);
    return d;
}

SfxParams sfxParams(JSContext* ctx, JSValueConst o) {
    SfxParams p;
    std::string base = propStr(ctx, o, "preset", "");
    if (!base.empty()) sfxPreset(base, p);
    if (has(ctx, o, "wave")) p.wave = waveFromName(propStr(ctx, o, "wave", "square"));
    p.frequency = propf(ctx, o, "freq", p.frequency);
    p.frequencyEnd = propf(ctx, o, "freqEnd", has(ctx, o, "freq") && !has(ctx, o, "freqEnd") ? p.frequency : p.frequencyEnd);
    p.attack = propf(ctx, o, "attack", p.attack);
    p.sustain = propf(ctx, o, "sustain", p.sustain);
    p.release = propf(ctx, o, "release", p.release);
    p.volume = propf(ctx, o, "volume", p.volume);
    p.duty = propf(ctx, o, "duty", p.duty);
    p.vibratoDepth = propf(ctx, o, "vibrato", p.vibratoDepth);
    p.vibratoSpeed = propf(ctx, o, "vibratoSpeed", p.vibratoSpeed);
    p.arpeggio = propf(ctx, o, "arpeggio", p.arpeggio);
    p.lowpass = propf(ctx, o, "lowpass", p.lowpass);
    p.tremolo = propf(ctx, o, "tremolo", p.tremolo);
    return p;
}

std::string jsonKey(JSContext* ctx, JSValueConst o) {
    JSValue j = JS_JSONStringify(ctx, o, JS_UNDEFINED, JS_UNDEFINED);
    std::string s = str(ctx, j);
    JS_FreeValue(ctx, j);
    return s;
}

// --- Imagenes ---------------------------------------------------------------
NATIVE(n_setImage) {
    Engine* en = engineOf(ctx);
    Entity* e = en->scene().get(integer(ctx, ARG(0)));
    if (!e) return JS_NewInt32(ctx, -1);
    std::string name = str(ctx, ARG(1));
    e->texture = name.empty() ? -1 : en->loadImage(name, argc > 2 ? JS_ToBool(ctx, ARG(2)) > 0 : true);
    return JS_NewInt32(ctx, e->texture);
}

NATIVE(n_imageCreate) {
    int w = integer(ctx, ARG(1)), h = integer(ctx, ARG(2));
    if (w <= 0 || h <= 0 || w > 4096 || h > 4096) return JS_NewInt32(ctx, -1);
    Image img;
    img.width = w;
    img.height = h;
    img.rgba.assign(size_t(w) * h * 4, 0);
    JSValueConst arr = ARG(3);
    for (uint32_t i = 0; i < img.rgba.size(); ++i) {
        JSValue v = JS_GetPropertyUint32(ctx, arr, i);
        int32_t x = 0;
        JS_ToInt32(ctx, &x, v);
        JS_FreeValue(ctx, v);
        img.rgba[i] = static_cast<uint8_t>(x < 0 ? 0 : (x > 255 ? 255 : x));
    }
    return JS_NewInt32(ctx, engineOf(ctx)->addImage(str(ctx, ARG(0)), img, !(JS_ToBool(ctx, ARG(4)) > 0)));
}

NATIVE(n_imageSize) {
    Engine* en = engineOf(ctx);
    int id = en->loadImage(str(ctx, ARG(0)), true);
    const Texture* t = en->renderer().texture(id);
    JSValue arr = JS_NewArray(ctx);
    JS_SetPropertyUint32(ctx, arr, 0, JS_NewInt32(ctx, t ? t->width() : 0));
    JS_SetPropertyUint32(ctx, arr, 1, JS_NewInt32(ctx, t ? t->height() : 0));
    return arr;
}

NATIVE(n_setUV) {
    Entity* e = engineOf(ctx)->scene().get(integer(ctx, ARG(0)));
    if (e)
        for (int i = 0; i < 4; ++i) e->uvRect[i] = static_cast<float>(num(ctx, ARG(i + 1), i < 2 ? 0 : 1));
    return JS_UNDEFINED;
}

NATIVE(n_setAlpha) {
    Entity* e = engineOf(ctx)->scene().get(integer(ctx, ARG(0)));
    if (e) e->alpha = static_cast<float>(num(ctx, ARG(1), 1));
    return JS_UNDEFINED;
}

NATIVE(n_getAlpha) {
    Entity* e = engineOf(ctx)->scene().get(integer(ctx, ARG(0)));
    return JS_NewFloat64(ctx, e ? e->alpha : 0);
}

NATIVE(n_uiImage) {
    Engine* en = engineOf(ctx);
    int id = en->loadImage(str(ctx, ARG(0)), argc > 13 ? JS_ToBool(ctx, ARG(13)) > 0 : true);
    const Texture* t = en->renderer().texture(id);
    if (!t) return JS_UNDEFINED;
    Color c{static_cast<float>(num(ctx, ARG(5), 1)), static_cast<float>(num(ctx, ARG(6), 1)),
            static_cast<float>(num(ctx, ARG(7), 1)), static_cast<float>(num(ctx, ARG(8), 1))};
    en->overlay().image(t->id(), static_cast<float>(num(ctx, ARG(1))), static_cast<float>(num(ctx, ARG(2))),
                        static_cast<float>(num(ctx, ARG(3))), static_cast<float>(num(ctx, ARG(4))), c,
                        static_cast<float>(num(ctx, ARG(9), 0)), static_cast<float>(num(ctx, ARG(10), 0)),
                        static_cast<float>(num(ctx, ARG(11), 1)), static_cast<float>(num(ctx, ARG(12), 1)));
    return JS_UNDEFINED;
}

NATIVE(n_uiCircle) {
    Color c{static_cast<float>(num(ctx, ARG(3), 1)), static_cast<float>(num(ctx, ARG(4), 1)),
            static_cast<float>(num(ctx, ARG(5), 1)), static_cast<float>(num(ctx, ARG(6), 1))};
    engineOf(ctx)->overlay().circle(static_cast<float>(num(ctx, ARG(0))), static_cast<float>(num(ctx, ARG(1))),
                                    static_cast<float>(num(ctx, ARG(2), 10)), c);
    return JS_UNDEFINED;
}

NATIVE(n_touches) {
    (void)argc; (void)argv;
    const Input& in = engineOf(ctx)->input();
    JSValue arr = JS_NewArray(ctx);
    for (size_t i = 0; i < in.touches.size(); ++i) {
        JSValue t = JS_NewObject(ctx);
        JS_SetPropertyStr(ctx, t, "id", JS_NewInt32(ctx, in.touches[i].id));
        JS_SetPropertyStr(ctx, t, "x", JS_NewFloat64(ctx, in.touches[i].x));
        JS_SetPropertyStr(ctx, t, "y", JS_NewFloat64(ctx, in.touches[i].y));
        JS_SetPropertyUint32(ctx, arr, static_cast<uint32_t>(i), t);
    }
    return arr;
}

// --- Audio ------------------------------------------------------------------
NATIVE(n_sfx) {
    Engine* en = engineOf(ctx);
    JSValueConst what = ARG(0);
    int sound = -1;
    if (JS_IsString(what)) {
        std::string name = str(ctx, what);
        size_t dot = name.rfind('.');
        if (dot != std::string::npos && (name.substr(dot) == ".wav" || name.substr(dot) == ".WAV")) sound = en->loadSound(name);
        else sound = en->presetSound(name);
    } else if (JS_IsObject(what)) {
        static std::unordered_map<std::string, int> cache;
        std::string key = jsonKey(ctx, what);
        auto it = cache.find(key);
        if (it != cache.end()) sound = it->second;
        else sound = cache[key] = en->audio().addSound(synthesize(sfxParams(ctx, what)));
    }
    if (sound < 0) return JS_NewInt32(ctx, -1);
    float vol = static_cast<float>(num(ctx, ARG(1), 1));
    float pitch = static_cast<float>(num(ctx, ARG(2), 1));
    float pan = static_cast<float>(num(ctx, ARG(3), 0));
    bool loop = JS_ToBool(ctx, ARG(4)) > 0;
    return JS_NewInt32(ctx, en->audio().play(sound, vol, pitch, pan, loop));
}

NATIVE(n_stopSound) {
    engineOf(ctx)->audio().stop(integer(ctx, ARG(0)));
    return JS_UNDEFINED;
}

NATIVE(n_music) {
    Engine* en = engineOf(ctx);
    JSValueConst def = ARG(0);
    float vol = static_cast<float>(num(ctx, ARG(1), 0.5));
    int sound = -1;
    if (JS_IsString(def)) {
        sound = en->loadSound(str(ctx, def));
    } else if (JS_IsObject(def)) {
        static std::unordered_map<std::string, int> cache;
        std::string key = jsonKey(ctx, def);
        auto it = cache.find(key);
        if (it != cache.end()) {
            sound = it->second;
        } else {
            std::vector<MusicTrack> tracks;
            JSValue arr = JS_GetPropertyStr(ctx, def, "tracks");
            int64_t len = 0;
            JS_GetLength(ctx, arr, &len);
            for (int64_t i = 0; i < len; ++i) {
                JSValue t = JS_GetPropertyUint32(ctx, arr, static_cast<uint32_t>(i));
                MusicTrack mt;
                mt.notes = propStr(ctx, t, "notes", "");
                mt.wave = waveFromName(propStr(ctx, t, "wave", "square"));
                mt.volume = propf(ctx, t, "volume", 0.25f);
                mt.duty = propf(ctx, t, "duty", 0.5f);
                mt.release = propf(ctx, t, "release", 0.05f);
                mt.octaveShift = static_cast<int>(prop(ctx, t, "octave", 0));
                tracks.push_back(mt);
                JS_FreeValue(ctx, t);
            }
            JS_FreeValue(ctx, arr);
            auto samples = renderMusic(tracks, propf(ctx, def, "bpm", 120), static_cast<int>(prop(ctx, def, "steps", 2)));
            sound = cache[key] = en->audio().addSound(std::move(samples));
        }
    }
    if (sound >= 0) en->audio().playMusic(sound, vol);
    return JS_NewBool(ctx, sound >= 0);
}

NATIVE(n_stopMusic) {
    (void)argc; (void)argv;
    engineOf(ctx)->audio().stopMusic();
    return JS_UNDEFINED;
}

NATIVE(n_volume) {
    engineOf(ctx)->audio().setMasterVolume(static_cast<float>(num(ctx, ARG(0), 1)));
    return JS_UNDEFINED;
}

NATIVE(n_sfxNames) {
    (void)argc; (void)argv;
    JSValue arr = JS_NewArray(ctx);
    auto names = sfxPresetNames();
    for (size_t i = 0; i < names.size(); ++i)
        JS_SetPropertyUint32(ctx, arr, static_cast<uint32_t>(i), JS_NewString(ctx, names[i].c_str()));
    return arr;
}

// --- Particulas ---------------------------------------------------------------
NATIVE(n_burst) {
    JSValueConst o = ARG(0);
    engineOf(ctx)->particles().burst(particleDesc(ctx, o), propVec(ctx, o, "position", Vec3(0, 0, 0)),
                                     static_cast<int>(prop(ctx, o, "count", 30)));
    return JS_UNDEFINED;
}

NATIVE(n_emitter) {
    JSValueConst o = ARG(0);
    int follow = static_cast<int>(prop(ctx, o, "follow", -1));
    Vec3 pos = propVec(ctx, o, follow >= 0 ? "offset" : "position", Vec3(0, 0, 0));
    return JS_NewInt32(ctx, engineOf(ctx)->particles().addEmitter(particleDesc(ctx, o), pos,
                                                                  propf(ctx, o, "rate", 20), follow));
}

NATIVE(n_emitterSet) {
    ParticleSystem& ps = engineOf(ctx)->particles();
    int id = integer(ctx, ARG(0));
    int what = integer(ctx, ARG(1));
    if (what == 0) ps.setEmitterPosition(id, Vec3(static_cast<float>(num(ctx, ARG(2))), static_cast<float>(num(ctx, ARG(3))),
                                                  static_cast<float>(num(ctx, ARG(4)))));
    else if (what == 1) ps.setEmitterActive(id, JS_ToBool(ctx, ARG(2)) > 0);
    else if (what == 2) ps.removeEmitter(id);
    return JS_UNDEFINED;
}

// --- Fisica -----------------------------------------------------------------
NATIVE(n_bodyAdd) {
    JSValueConst o = ARG(1);
    BodyDesc d;
    std::string shape = propStr(ctx, o, "shape", "auto");
    d.shape = (shape == "sphere" || shape == "esfera") ? BodyShape::Sphere
            : (shape == "box" || shape == "caja") ? BodyShape::Box : BodyShape::Auto;
    d.mass = propBool(ctx, o, "static", false) ? 0.0f : propf(ctx, o, "mass", 1);
    d.bounce = propf(ctx, o, "bounce", 0);
    d.friction = propf(ctx, o, "friction", 0.4f);
    d.trigger = propBool(ctx, o, "trigger", false);
    d.kinematic = propBool(ctx, o, "kinematic", false);
    d.gravityScale = propf(ctx, o, "gravityScale", 1);
    d.size = propVec(ctx, o, "size", Vec3(0, 0, 0));
    d.offset = propVec(ctx, o, "offset", Vec3(0, 0, 0));
    d.lockZ = propBool(ctx, o, "lockZ", false);
    return JS_NewInt32(ctx, engineOf(ctx)->physics().add(integer(ctx, ARG(0)), d));
}

NATIVE(n_bodyRemove) {
    engineOf(ctx)->physics().removeEntity(integer(ctx, ARG(0)));
    return JS_UNDEFINED;
}

Body* bodyOf(JSContext* ctx, JSValueConst ent) {
    PhysicsWorld& w = engineOf(ctx)->physics();
    return w.body(w.bodyOfEntity(integer(ctx, ent)));
}

NATIVE(n_bodyGet) {
    Body* b = bodyOf(ctx, ARG(0));
    int what = integer(ctx, ARG(1));
    if (!b) return JS_NewFloat64(ctx, 0);
    switch (what) {
        case 0: return JS_NewFloat64(ctx, b->velocity.x);
        case 1: return JS_NewFloat64(ctx, b->velocity.y);
        case 2: return JS_NewFloat64(ctx, b->velocity.z);
        case 3: return JS_NewBool(ctx, b->onGround);
        default: return JS_NewFloat64(ctx, 0);
    }
}

NATIVE(n_bodySet) {
    Body* b = bodyOf(ctx, ARG(0));
    if (!b) return JS_UNDEFINED;
    int what = integer(ctx, ARG(1));
    float v = static_cast<float>(num(ctx, ARG(2)));
    if (what == 0) b->velocity.x = v;
    else if (what == 1) b->velocity.y = v;
    else if (what == 2) b->velocity.z = v;
    else if (what == 4) b->velocity = Vec3(v, static_cast<float>(num(ctx, ARG(3))), static_cast<float>(num(ctx, ARG(4))));
    else if (what == 5) b->velocity += Vec3(v, static_cast<float>(num(ctx, ARG(3))), static_cast<float>(num(ctx, ARG(4)))) *
                                       (b->desc.mass > 0 ? 1.0f / b->desc.mass : 0.0f);
    return JS_UNDEFINED;
}

NATIVE(n_gravity) {
    engineOf(ctx)->physics().gravity = Vec3(static_cast<float>(num(ctx, ARG(0))), static_cast<float>(num(ctx, ARG(1), -9.8)),
                                            static_cast<float>(num(ctx, ARG(2))));
    return JS_UNDEFINED;
}

NATIVE(n_contacts) {
    (void)argc; (void)argv;
    const auto& c = engineOf(ctx)->physics().contacts();
    JSValue arr = JS_NewArray(ctx);
    uint32_t k = 0;
    for (const auto& p : c) {
        JS_SetPropertyUint32(ctx, arr, k++, JS_NewInt32(ctx, p.first));
        JS_SetPropertyUint32(ctx, arr, k++, JS_NewInt32(ctx, p.second));
    }
    return arr;
}

NATIVE(n_raycast) {
    Engine* en = engineOf(ctx);
    Vec3 o(static_cast<float>(num(ctx, ARG(0))), static_cast<float>(num(ctx, ARG(1))), static_cast<float>(num(ctx, ARG(2))));
    Vec3 d(static_cast<float>(num(ctx, ARG(3))), static_cast<float>(num(ctx, ARG(4))), static_cast<float>(num(ctx, ARG(5))));
    float dist = 0;
    int hit = en->physics().raycast(en->scene(), o, d, static_cast<float>(num(ctx, ARG(6), 100)), dist);
    if (hit < 0) return JS_NULL;
    JSValue arr = JS_NewArray(ctx);
    JS_SetPropertyUint32(ctx, arr, 0, JS_NewInt32(ctx, hit));
    JS_SetPropertyUint32(ctx, arr, 1, JS_NewFloat64(ctx, dist));
    return arr;
}

NATIVE(n_include) { return JS_NewBool(ctx, engineOf(ctx)->includeScript(str(ctx, ARG(0)))); }

NATIVE(n_loadGame) {
    engineOf(ctx)->requestGame(str(ctx, ARG(0)));
    return JS_UNDEFINED;
}

NATIVE(n_back) {
    (void)argc; (void)argv;
    return JS_NewBool(ctx, engineOf(ctx)->goBack());
}

NATIVE(n_canGoBack) {
    (void)argc; (void)argv;
    return JS_NewBool(ctx, engineOf(ctx)->canGoBack());
}

NATIVE(n_exists) {
    Engine* en = engineOf(ctx);
    return JS_NewBool(ctx, fs::readFile(fs::join(en->rootDir().empty() ? en->gameDir() : en->rootDir(),
                                                 str(ctx, ARG(0)))).has_value());
}

NATIVE(n_readText) {
    auto data = fs::readFile(fs::join(engineOf(ctx)->gameDir(), str(ctx, ARG(0))));
    if (!data) return JS_NULL;
    return JS_NewStringLen(ctx, data->data(), data->size());
}

NATIVE(n_platform) {
    (void)argc; (void)argv;
#if defined(__ANDROID__)
    return JS_NewString(ctx, "android");
#elif defined(_WIN32)
    return JS_NewString(ctx, "windows");
#elif defined(__APPLE__)
    return JS_NewString(ctx, "mac");
#else
    return JS_NewString(ctx, "linux");
#endif
}


// --- Archivos (para el editor) -------------------------------------------------
namespace stdfs = std::filesystem;

// Rutas en UTF-8 (tildes y ñ funcionan tambien en Windows).
stdfs::path upath(const std::string& s) { return stdfs::path(reinterpret_cast<const char8_t*>(s.c_str())); }
std::string ustr(const stdfs::path& p) {
    auto u = p.u8string();
    return std::string(u.begin(), u.end());
}

NATIVE(n_fsList) {
    JSValue arr = JS_NewArray(ctx);
    std::error_code ec;
    uint32_t i = 0;
    std::vector<std::pair<std::string, bool>> items;
    for (const auto& e : stdfs::directory_iterator(upath(str(ctx, ARG(0))), ec)) {
        std::string name = ustr(e.path().filename());
        if (!name.empty() && name[0] == '.') continue;
        items.emplace_back(name, e.is_directory(ec));
    }
    std::sort(items.begin(), items.end());
    for (const auto& it : items) {
        JSValue o = JS_NewObject(ctx);
        JS_SetPropertyStr(ctx, o, "name", JS_NewString(ctx, it.first.c_str()));
        JS_SetPropertyStr(ctx, o, "dir", JS_NewBool(ctx, it.second));
        JS_SetPropertyUint32(ctx, arr, i++, o);
    }
    return arr;
}

NATIVE(n_fsRead) {
    std::ifstream in(upath(str(ctx, ARG(0))), std::ios::binary);
    if (!in) return JS_NULL;
    std::ostringstream ss;
    ss << in.rdbuf();
    std::string s = ss.str();
    return JS_NewStringLen(ctx, s.data(), s.size());
}

NATIVE(n_fsWrite) {
    stdfs::path p = upath(str(ctx, ARG(0)));
    std::error_code ec;
    if (p.has_parent_path()) stdfs::create_directories(p.parent_path(), ec);
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out) return JS_NewBool(ctx, false);
    std::string data = str(ctx, ARG(1));
    out.write(data.data(), static_cast<std::streamsize>(data.size()));
    return JS_NewBool(ctx, static_cast<bool>(out));
}

NATIVE(n_fsMkdir) {
    std::error_code ec;
    stdfs::create_directories(upath(str(ctx, ARG(0))), ec);
    return JS_NewBool(ctx, !ec);
}

NATIVE(n_fsRemove) {
    std::error_code ec;
    stdfs::remove_all(upath(str(ctx, ARG(0))), ec);
    return JS_NewBool(ctx, !ec);
}

NATIVE(n_fsRename) {
    std::error_code ec;
    stdfs::rename(upath(str(ctx, ARG(0))), upath(str(ctx, ARG(1))), ec);
    return JS_NewBool(ctx, !ec);
}

NATIVE(n_fsExists) {
    std::error_code ec;
    return JS_NewBool(ctx, stdfs::exists(upath(str(ctx, ARG(0))), ec));
}

NATIVE(n_projectsDir) {
    (void)argc; (void)argv;
    return JS_NewString(ctx, engineOf(ctx)->projectsDir.c_str());
}

NATIVE(n_clipGet) {
    (void)argc; (void)argv;
    auto& h = engineOf(ctx)->hooks;
    return JS_NewString(ctx, h.getClipboard ? h.getClipboard().c_str() : "");
}

NATIVE(n_clipSet) {
    auto& h = engineOf(ctx)->hooks;
    if (h.setClipboard) h.setClipboard(str(ctx, ARG(0)));
    return JS_NewBool(ctx, static_cast<bool>(h.setClipboard));
}

NATIVE(n_exportProject) {
    auto& h = engineOf(ctx)->hooks;
    if (!h.exportProject) return JS_NewString(ctx, "ERROR: este sistema aun no puede exportar desde la app");
    return JS_NewString(ctx, h.exportProject(str(ctx, ARG(0)), str(ctx, ARG(1))).c_str());
}

NATIVE(n_openPath) {
    auto& h = engineOf(ctx)->hooks;
    if (h.openPath) h.openPath(str(ctx, ARG(0)));
    return JS_NewBool(ctx, static_cast<bool>(h.openPath));
}

NATIVE(n_lastError) {
    (void)argc; (void)argv;
    return JS_NewString(ctx, engineOf(ctx)->lastError().c_str());
}

NATIVE(n_clearError) {
    (void)argc; (void)argv;
    engineOf(ctx)->clearLastError();
    return JS_UNDEFINED;
}

NATIVE(n_typed) {
    (void)argc; (void)argv;
    return JS_NewString(ctx, engineOf(ctx)->input().typed.c_str());
}

NATIVE(n_keyEvents) {
    (void)argc; (void)argv;
    const auto& ev = engineOf(ctx)->input().keyEvents;
    JSValue arr = JS_NewArray(ctx);
    for (size_t i = 0; i < ev.size(); ++i)
        JS_SetPropertyUint32(ctx, arr, static_cast<uint32_t>(i), JS_NewString(ctx, ev[i].c_str()));
    return arr;
}

NATIVE(n_wheel) {
    (void)argc; (void)argv;
    return JS_NewFloat64(ctx, engineOf(ctx)->input().wheel);
}

// --- Internet -----------------------------------------------------------------
NATIVE(n_httpStart) {
    JSValueConst o = ARG(0);
    HttpRequest req;
    req.url = propStr(ctx, o, "url", "");
    req.method = propStr(ctx, o, "method", has(ctx, o, "body") ? "POST" : "GET");
    req.body = propStr(ctx, o, "body", "");
    req.timeoutSeconds = static_cast<int>(prop(ctx, o, "timeout", 120));
    if (has(ctx, o, "headers")) {
        JSValue h = JS_GetPropertyStr(ctx, o, "headers");
        JSPropertyEnum* props = nullptr;
        uint32_t count = 0;
        if (JS_GetOwnPropertyNames(ctx, &props, &count, h, JS_GPN_STRING_MASK | JS_GPN_ENUM_ONLY) == 0) {
            for (uint32_t i = 0; i < count; ++i) {
                const char* key = JS_AtomToCString(ctx, props[i].atom);
                JSValue v = JS_GetProperty(ctx, h, props[i].atom);
                req.headers.emplace_back(key ? key : "", str(ctx, v));
                JS_FreeValue(ctx, v);
                if (key) JS_FreeCString(ctx, key);
            }
            JS_FreePropertyEnum(ctx, props, count);
        }
        JS_FreeValue(ctx, h);
    }
    if (req.url.rfind("https://", 0) != 0 && req.url.rfind("http://", 0) != 0) return JS_NewInt32(ctx, -1);
    return JS_NewInt32(ctx, engineOf(ctx)->http().start(req));
}

NATIVE(n_httpPoll) {
    (void)argc; (void)argv;
    auto done = engineOf(ctx)->http().poll();
    JSValue arr = JS_NewArray(ctx);
    for (size_t i = 0; i < done.size(); ++i) {
        JSValue o = JS_NewObject(ctx);
        JS_SetPropertyStr(ctx, o, "id", JS_NewInt32(ctx, done[i].id));
        JS_SetPropertyStr(ctx, o, "status", JS_NewInt32(ctx, done[i].status));
        JS_SetPropertyStr(ctx, o, "body", JS_NewStringLen(ctx, done[i].body.data(), done[i].body.size()));
        JS_SetPropertyStr(ctx, o, "error", JS_NewString(ctx, done[i].error.c_str()));
        JS_SetPropertyUint32(ctx, arr, static_cast<uint32_t>(i), o);
    }
    return arr;
}

// --- Compilar APK ---------------------------------------------------------------
NATIVE(n_buildApk) {
    Engine* en = engineOf(ctx);
    std::string dir = str(ctx, ARG(0)), name = str(ctx, ARG(1)), id = argc > 2 ? str(ctx, ARG(2)) : "";
    auto tpl = fs::readFile(fs::join(en->rootDir(), "plantilla.apk"));
    if (!tpl) return JS_NewString(ctx, "ERROR: falta la plantilla de Android (plantilla.apk) en la app");
    ApkOptions opt;
    opt.appName = name.empty() ? "Mi juego" : name;
    opt.appId = id.empty() ? makeAppId(opt.appName) : id;
    std::error_code ec;
    stdfs::path root = upath(dir);
    for (auto it = stdfs::recursive_directory_iterator(root, ec); !ec && it != stdfs::recursive_directory_iterator(); it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        std::string rel = ustr(stdfs::relative(it->path(), root, ec));
        std::replace(rel.begin(), rel.end(), '\\', '/');
        if (rel.empty() || rel[0] == '.' || rel.find("/.") != std::string::npos) continue;
        if (rel.size() > 4 && rel.compare(rel.size() - 4, 4, ".apk") == 0) continue;
        std::ifstream in(it->path(), std::ios::binary);
        opt.gameFiles.emplace_back(rel, std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()));
    }
    bool hasMain = false;
    for (const auto& f : opt.gameFiles) hasMain |= f.first == "main.js";
    if (!hasMain) return JS_NewString(ctx, "ERROR: el proyecto no tiene main.js");
    std::vector<uint8_t> apk;
    std::string err;
    if (!buildApk(std::vector<uint8_t>(tpl->begin(), tpl->end()), opt, apk, err)) return JS_NewString(ctx, ("ERROR: " + err).c_str());
    std::string file;
    for (char c : opt.appName) file += (std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_') ? c : '-';
    file += ".apk";
    if (en->hooks.saveApk) return JS_NewString(ctx, en->hooks.saveApk(apk, file).c_str());
    stdfs::path out = upath(en->projectsDir).parent_path() / "Exportados";
    stdfs::create_directories(out, ec);
    std::ofstream o(out / upath(file), std::ios::binary);
    o.write(reinterpret_cast<const char*>(apk.data()), static_cast<std::streamsize>(apk.size()));
    if (!o) return JS_NewString(ctx, "ERROR: no se pudo guardar el APK");
    return JS_NewString(ctx, ustr(out / upath(file)).c_str());
}

NATIVE(n_quit) {
    (void)argc; (void)argv;
    engineOf(ctx)->requestQuit();
    return JS_UNDEFINED;
}

struct NativeFn {
    const char* name;
    JSCFunction* fn;
    int length;
};

const NativeFn kNatives[] = {
    {"log", n_log, 2},
    {"version", n_version, 0},
    {"create", n_create, 1},
    {"destroy", n_destroy, 1},
    {"alive", n_alive, 1},
    {"clear", n_clear, 0},
    {"count", n_count, 0},
    {"set", n_set, 5},
    {"setComp", n_setComp, 4},
    {"get", n_get, 3},
    {"setMaterial", n_setMaterial, 2},
    {"getMaterial", n_getMaterial, 1},
    {"setVisible", n_setVisible, 2},
    {"getVisible", n_getVisible, 1},
    {"camera", n_camera, 7},
    {"light", n_light, 7},
    {"sky", n_sky, 9},
    {"env", n_env, 2},
    {"materialCount", n_materialCount, 0},
    {"findMaterial", n_findMaterial, 1},
    {"materialName", n_materialName, 1},
    {"searchMaterials", n_searchMaterials, 2},
    {"key", n_key, 1},
    {"pointer", n_pointer, 1},
    {"time", n_time, 0},
    {"screen", n_screen, 1},
    {"quit", n_quit, 0},
    {"httpStart", n_httpStart, 1},
    {"buildApk", n_buildApk, 3},
    {"httpPoll", n_httpPoll, 0},
    {"fsList", n_fsList, 1},
    {"fsRead", n_fsRead, 1},
    {"fsWrite", n_fsWrite, 2},
    {"fsMkdir", n_fsMkdir, 1},
    {"fsRemove", n_fsRemove, 1},
    {"fsRename", n_fsRename, 2},
    {"fsExists", n_fsExists, 1},
    {"projectsDir", n_projectsDir, 0},
    {"clipGet", n_clipGet, 0},
    {"clipSet", n_clipSet, 1},
    {"exportProject", n_exportProject, 2},
    {"openPath", n_openPath, 1},
    {"lastError", n_lastError, 0},
    {"clearError", n_clearError, 0},
    {"typed", n_typed, 0},
    {"keyEvents", n_keyEvents, 0},
    {"wheel", n_wheel, 0},
    {"loadGame", n_loadGame, 1},
    {"include", n_include, 1},
    {"back", n_back, 0},
    {"canGoBack", n_canGoBack, 0},
    {"exists", n_exists, 1},
    {"readText", n_readText, 1},
    {"platform", n_platform, 0},
    {"setArc", n_setArc, 2},
    {"setImage", n_setImage, 3},
    {"imageSize", n_imageSize, 1},
    {"imageCreate", n_imageCreate, 5},
    {"setUV", n_setUV, 5},
    {"setAlpha", n_setAlpha, 2},
    {"getAlpha", n_getAlpha, 1},
    {"uiImage", n_uiImage, 14},
    {"uiCircle", n_uiCircle, 7},
    {"touches", n_touches, 0},
    {"sfx", n_sfx, 5},
    {"stopSound", n_stopSound, 1},
    {"music", n_music, 2},
    {"stopMusic", n_stopMusic, 0},
    {"volume", n_volume, 1},
    {"sfxNames", n_sfxNames, 0},
    {"burst", n_burst, 1},
    {"emitter", n_emitter, 1},
    {"emitterSet", n_emitterSet, 5},
    {"bodyAdd", n_bodyAdd, 2},
    {"bodyRemove", n_bodyRemove, 1},
    {"bodyGet", n_bodyGet, 2},
    {"bodySet", n_bodySet, 5},
    {"gravity", n_gravity, 3},
    {"contacts", n_contacts, 0},
    {"raycast", n_raycast, 7},
    {"setUnlit", n_setUnlit, 2},
    {"getUnlit", n_getUnlit, 1},
    {"background", n_background, 3},
    {"camera2D", n_camera2D, 3},
    {"camera3D", n_camera3D, 0},
    {"uiRect", n_uiRect, 8},
    {"uiText", n_uiText, 9},
    {"uiTextWidth", n_uiTextWidth, 4},
    {"uiRound", n_uiRound, 14},
    {"uiRing", n_uiRing, 10},
    {"uiLine", n_uiLine, 9},
    {"uiGlow", n_uiGlow, 7},
    {"uiTri", n_uiTri, 11},
    {"uiTextLine", n_uiTextLine, 11},
    {"loadSave", n_loadSave, 0},
    {"writeSave", n_writeSave, 1},
};

}  // namespace

ScriptEngine::~ScriptEngine() { shutdown(); }

bool ScriptEngine::init(Engine& engine) {
    shutdown();
    hasError_ = false;
    rt_ = JS_NewRuntime();
    if (!rt_) return false;
    ctx_ = JS_NewContext(rt_);
    if (!ctx_) return false;
    JS_SetContextOpaque(ctx_, &engine);

    JSValue global = JS_GetGlobalObject(ctx_);
    JSValue natives = JS_NewObject(ctx_);
    for (const NativeFn& f : kNatives)
        JS_SetPropertyStr(ctx_, natives, f.name, JS_NewCFunction(ctx_, f.fn, f.name, f.length));
    JS_SetPropertyStr(ctx_, global, "__n", natives);
    JS_FreeValue(ctx_, global);

    if (!run(kPrelude, "<nioro-prelude>")) return false;
    // Biblioteca de objetos, animaciones, texturas, fisicas y efectos.
    std::string biblioteca;
    for (const char* const* p = kBibliotecaPartes; *p; ++p) biblioteca += *p;
    return run(biblioteca, "<nioro-biblioteca>");
}

void ScriptEngine::shutdown() {
    if (ctx_) JS_FreeContext(ctx_);
    if (rt_) JS_FreeRuntime(rt_);
    ctx_ = nullptr;
    rt_ = nullptr;
}

void ScriptEngine::reportException() {
    hasError_ = true;
    JSValue exc = JS_GetException(ctx_);
    std::string msg = str(ctx_, exc);
    JSValue stack = JS_GetPropertyStr(ctx_, exc, "stack");
    if (!JS_IsUndefined(stack)) msg += "\n" + str(ctx_, stack);
    JS_FreeValue(ctx_, stack);
    JS_FreeValue(ctx_, exc);
    lastError_ = msg;
    NIORO_ERROR("JavaScript: " + msg);
}

bool ScriptEngine::run(const std::string& source, const std::string& filename) {
    if (!ctx_) return false;
    JSValue r = JS_Eval(ctx_, source.c_str(), source.size(), filename.c_str(), JS_EVAL_TYPE_GLOBAL);
    bool ok = !JS_IsException(r);
    if (!ok) reportException();
    JS_FreeValue(ctx_, r);
    return ok;
}

bool ScriptEngine::callGlobal(const char* name, double arg, bool withArg) {
    if (!ctx_) return false;
    JSValue global = JS_GetGlobalObject(ctx_);
    JSValue fn = JS_GetPropertyStr(ctx_, global, name);
    bool ok = true;
    if (JS_IsFunction(ctx_, fn)) {
        JSValue a = JS_NewFloat64(ctx_, arg);
        JSValue r = JS_Call(ctx_, fn, global, withArg ? 1 : 0, &a);
        if (JS_IsException(r)) {
            ok = false;
            reportException();
        }
        JS_FreeValue(ctx_, r);
        JS_FreeValue(ctx_, a);
    }
    JS_FreeValue(ctx_, fn);
    JS_FreeValue(ctx_, global);
    // Ejecuta trabajos pendientes (promesas).
    JSContext* pctx = nullptr;
    while (JS_ExecutePendingJob(rt_, &pctx) > 0) {
    }
    return ok;
}

void ScriptEngine::start() { callGlobal("__nioroStart", 0, false); }

void ScriptEngine::update(double dt) {
    // Si un script falla repetidamente no inundamos el log cada frame.
    if (hasError_) return;
    callGlobal("__nioroUpdate", dt, true);
}

}  // namespace nioro
