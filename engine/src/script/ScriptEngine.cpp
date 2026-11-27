#include "nioro/script/ScriptEngine.h"

#include <cmath>

#include "quickjs.h"

#include "nioro/Engine.h"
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

  class Entity {
    constructor(id) {
      this.id = id;
      this.position = new Vec3Proxy(id, 0);
      this.rotation = new Vec3Proxy(id, 1);
      this.scale = new Vec3Proxy(id, 2);
      this.color = new Vec3Proxy(id, 3);
    }
    setPosition(x, y, z) { n.set(this.id, 0, x, y, z); return this; }
    setRotation(x, y, z) { n.set(this.id, 1, x, y, z); return this; }
    setScale(x, y, z) {
      if (y === undefined) { y = x; z = x; }
      n.set(this.id, 2, x, y, z); return this;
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
    destroy() { n.destroy(this.id); }
    distanceTo(o) {
      const dx = this.position.x - o.position.x, dy = this.position.y - o.position.y,
            dz = this.position.z - o.position.z;
      return Math.sqrt(dx * dx + dy * dy + dz * dz);
    }
  }

  const arr3 = (a, d) => (a === undefined ? d : a);

  const scene = {
    create(mesh, opts) {
      opts = opts || {};
      const id = n.create(String(mesh || "cube"));
      if (id < 0) throw new Error("Forma desconocida: " + mesh);
      const e = new Entity(id);
      if (opts.position) e.setPosition(...opts.position);
      if (opts.rotation) e.setRotation(...opts.rotation);
      if (opts.scale !== undefined) {
        if (typeof opts.scale === "number") e.setScale(opts.scale);
        else e.setScale(...opts.scale);
      }
      if (opts.color) e.setColor(...opts.color);
      if (opts.material !== undefined) e.setMaterial(opts.material);
      if (opts.angle !== undefined) n.setArc(id, opts.angle);
      if (opts.unlit) n.setUnlit(id, true);
      return e;
    },
    clear() { n.clear(); },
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
      // Fondo de un color [r,g,b] (0..1). Sin argumentos vuelve al cielo.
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

  const watchedKeys = {};
  let pointerWasDown = false, pointerTapped = false;
  const input = {
    key(name) { return n.key(String(name)); },
    // true solo en el frame en que se pulsa la tecla.
    keyPressed(name) {
      name = String(name);
      if (!(name in watchedKeys)) watchedKeys[name] = n.key(name);
      return n.key(name) && !watchedKeys[name];
    },
    get pointer() { return { x: n.pointer(0), y: n.pointer(1), down: n.pointer(2) > 0 }; },
    // true solo en el frame en que se toca la pantalla / se hace clic.
    get tapped() { return pointerTapped; },
  };

  const toColor = (c) => {
    c = c || [1, 1, 1, 1];
    return [c[0], c[1], c[2], c[3] === undefined ? 1 : c[3]];
  };
  const ALIGN = { left: 0, center: 1, right: 2 };
  const ui = {
    text(t, x, y, o) {
      o = o || {};
      const c = toColor(o.color);
      n.uiText(String(t), x, y, o.size || 24, c[0], c[1], c[2], c[3], ALIGN[o.align] || 0);
    },
    rect(x, y, w, h, color) {
      const c = toColor(color);
      n.uiRect(x, y, w, h, c[0], c[1], c[2], c[3]);
    },
    textWidth(t, size) { return n.uiTextWidth(String(t), size || 24); },
    // Boton: lo dibuja y devuelve true si lo tocaron en este frame.
    button(t, x, y, w, h, o) {
      o = o || {};
      const p = input.pointer;
      const over = p.x >= x && p.x <= x + w && p.y >= y && p.y <= y + h;
      const bg = toColor(o.background || [1, 1, 1, 0.15]);
      ui.rect(x, y, w, h, over && p.down ? [bg[0], bg[1], bg[2], Math.min(1, bg[3] + 0.2)] : bg);
      const size = o.size || h * 0.45;
      ui.text(t, x + w / 2, y + (h - size) / 2, { size, color: o.color, align: "center" });
      return over && pointerTapped;
    },
  };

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
  };

  g.__nioroStart = () => { for (const f of startCbs) f(); };
  g.__nioroUpdate = (dt) => {
    const down = n.pointer(2) > 0;
    pointerTapped = down && !pointerWasDown;
    pointerWasDown = down;
    for (const f of updateCbs) f(dt);
    for (const k in watchedKeys) watchedKeys[k] = n.key(k);
  };

  g.console = {
    log: (...a) => n.log(0, a.map(String).join(" ")),
    info: (...a) => n.log(0, a.map(String).join(" ")),
    warn: (...a) => n.log(1, a.map(String).join(" ")),
    error: (...a) => n.log(2, a.map(String).join(" ")),
  };
  g.nioro = nioro;
  g.scene = scene;
  g.materials = materials;
  g.input = input;
  g.ui = ui;
  g.storage = storage;
  g.Entity = Entity;
})(globalThis);
)JS";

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
    engineOf(ctx)->scene().destroy(integer(ctx, ARG(0)));
    return JS_UNDEFINED;
}

NATIVE(n_alive) {
    return JS_NewBool(ctx, engineOf(ctx)->scene().get(integer(ctx, ARG(0))) != nullptr);
}

NATIVE(n_clear) {
    (void)argc; (void)argv;
    engineOf(ctx)->scene().clear();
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
                                  static_cast<TextAlign>(align < 0 || align > 2 ? 0 : align));
    return JS_UNDEFINED;
}

NATIVE(n_uiTextWidth) {
    return JS_NewFloat64(ctx, engineOf(ctx)->overlay().textWidth(str(ctx, ARG(0)), static_cast<float>(num(ctx, ARG(1), 24))));
}

NATIVE(n_loadSave) {
    (void)argc; (void)argv;
    return JS_NewString(ctx, engineOf(ctx)->loadSave().c_str());
}

NATIVE(n_writeSave) { return JS_NewBool(ctx, engineOf(ctx)->writeSave(str(ctx, ARG(0)))); }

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
    {"setArc", n_setArc, 2},
    {"setUnlit", n_setUnlit, 2},
    {"getUnlit", n_getUnlit, 1},
    {"background", n_background, 3},
    {"camera2D", n_camera2D, 3},
    {"camera3D", n_camera3D, 0},
    {"uiRect", n_uiRect, 8},
    {"uiText", n_uiText, 9},
    {"uiTextWidth", n_uiTextWidth, 2},
    {"loadSave", n_loadSave, 0},
    {"writeSave", n_writeSave, 1},
};

}  // namespace

ScriptEngine::~ScriptEngine() { shutdown(); }

bool ScriptEngine::init(Engine& engine) {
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

    return run(kPrelude, "<nioro-prelude>");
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
