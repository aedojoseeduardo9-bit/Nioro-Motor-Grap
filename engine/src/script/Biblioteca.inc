// GENERADO por tools/gen_js_inc.py desde Biblioteca.js - no editar a mano.
static const char* const kBibliotecaPartes[] = {
R"NB(// =============================================================================
// Nioro Motor Grap - Biblioteca: objetos, animaciones, texturas, fisicas y efectos.
// Todo se genera combinando variantes (como los 64.000 materiales): no ocupa espacio.
// Se incrusta en el motor con tools/gen_js_inc.py (no editar el .inc a mano).
// =============================================================================
"use strict";
(function (g) {
  const B = {};
  const norm = (s) => String(s).normalize("NFD").replace(/[̀-ͯ]/g, "").toLowerCase();
  const palabras = (s) => norm(s).split(/[\s/,._-]+/).filter(Boolean);
  const TAU = Math.PI * 2;

  // Generador aleatorio determinista (mismo numero = mismo objeto siempre).
  function rng(seed) {
    let x = (Math.imul(seed + 1, 2654435761) ^ 0x9e3779b9) >>> 0 || 1;
    return () => { x ^= x << 13; x >>>= 0; x ^= x >>> 17; x ^= x << 5; x >>>= 0; return x / 4294967296; };
  }

  // Catalogo de combinaciones con nombres "A/B/C/D".
  function catalogo(dims) {
    const tam = dims.map((d) => d.v.length);
    const total = tam.reduce((a, b) => a * b, 1);
    const cat = {
      total, dims,
      get count() { return total; },
      decode(id) {
        id = Math.max(0, Math.min(total - 1, Math.floor(id)));
        const idx = [];
        for (let i = dims.length - 1; i >= 0; --i) { idx[i] = id % tam[i]; id = Math.floor(id / tam[i]); }
        return idx;
      },
      encode(idx) { let id = 0; for (let i = 0; i < dims.length; ++i) id = id * tam[i] + idx[i]; return id; },
      nombre(id) { return cat.decode(id).map((v, i) => dims[i].v[v]).join("/"); },
      name(id) { return cat.nombre(id); },
      // Mejor coincidencia ("arbol otono grande") -> id, o null.
      buscar(q) {
        if (typeof q === "number") return Math.max(0, Math.min(total - 1, q | 0));
        const tk = new Set(palabras(q));
        let alguno = false;
        const idx = dims.map((d) => {
          let mejor = -1, puntos = 0;
          d.v.forEach((nombre, i) => {
            const ws = palabras(nombre).filter((w) => w.length > 2 || tk.has(w));
            if (ws.length && ws.every((w) => tk.has(w)) && ws.length > puntos) { mejor = i; puntos = ws.length; }
          });
          if (mejor >= 0) alguno = true;
          return mejor >= 0 ? mejor : d.def || 0;
        });
        return alguno ? cat.encode(idx) : null;
      },
      find(q) { return cat.buscar(q); },
      // Todos los que contienen las palabras (hasta "limite").
      lista(q, limite) {
        limite = limite || 100;
        const tk = palabras(q || "");
        const r = [];
        for (let id = 0; id < total && r.length < limite; ++id) {
          const n = norm(cat.nombre(id));
          if (tk.every((t) => n.includes(t))) r.push(id);
        }
        return r;
      },
      search(q, limite) { return cat.lista(q, limite); },
      azar() { return Math.floor(Math.random() * total); },
      random() { return cat.azar(); },
    };
    return cat;
  }
  const resolver = (cat, x, tipo) => {
    const id = cat.buscar(x);
    if (id === null) throw new Error(tipo + " no encontrado: " + x);
    return id;
  };

  // ===========================================================================
  // OBJETOS
  // ===========================================================================
  const TEMAS = ["Natural", "Otoño", "Invierno", "Desierto", "Fantasía", "Noche", "Pastel", "Neón", "Dorado", "Ruinas", "Caramelo", "Espacial"];
  // Material de cada "papel" (madera, hoja, piedra...) segun el tema.
  const PAPELES = ["madera", "hoja", "piedra", "metal", "tela", "plastico", "brillo", "tejado", "agua", "piel"];
  const MAT = [
    ["Madera/Roble", "Vegetación/Césped", "Piedra/Granito", "Metal/Hierro", "Tela/Rojo", "Plástico/Rojo", "Metal/Oro/Pulido", "Ladrillo/Rojo", "Hielo/Glaciar/Pulido", "Plástico/Naranja/Claro"],
    ["Madera/Nogal", "Vegetación/Otoño", "Piedra/Arenisca", "Metal/Bronce", "Tela/Naranja", "Plástico/Naranja", "Metal/Cobre/Pulido", "Ladrillo/Marrón", "Hielo/Iceberg", "Plástico/Amarillo"],
    ["Madera/Pino/Claro", "Hielo/Nieve", "Piedra/Pizarra", "Metal/Plata", "Tela/Azul", "Plástico/Blanco", "Metal/Plata/Pulido", "Hielo/Nieve/Mate", "Hielo/Cristal/Pulido", "Plástico/Blanco"],
    ["Madera/Bambú", "Vegetación/Seco", "Piedra/Arenisca/Claro", "Metal/Latón", "Tela/Amarillo", "Plástico/Naranja", "Metal/Oro", "Baldosa/Terracota", "Hielo/Glaciar", "Cuero/Coñac"],
    ["Madera/Cerezo", "Vegetación/Lima", "Mármol/Rosa", "Metal/Titanio", "Tela/Morado", "Plástico/Morado/Claro", "Neón/Morado", "Baldosa/Azul", "Neón/Azul", "Plástico/Rojo/Muy Claro"],
    ["Madera/Ébano", "Vegetación/Selva/Oscuro", "Piedra/Basalto", "Metal/Cromo", "Tela/Azul/Oscuro", "Plástico/Negro", "Neón/Azul", "Ladrillo/Negro", "Neón/Azul/Oscuro", "Plástico/Azul/Claro"],
    ["Madera/Arce/Claro", "Vegetación/Lima/Muy Claro", "Mármol/Crema", "Metal/Plata/Satinado", "Tela/Morado/Muy Claro", "Plástico/Azul/Muy Claro", "Cerámica/Amarillo/Muy Claro", "Baldosa/Crema", "Hielo/Polar", "Plástico/Rojo/Muy Claro"],
    ["Fibra de Carbono/Negro", "Neón/Verde", "Fibra de Carbono/Gris", "Metal/Cromo/Pulido", "Neón/Morado", "Neón/Azul", "Neón/Amarillo", "Neón/Rojo", "Neón/Azul", "Neón/Naranja"],
    ["Madera/Caoba", "Metal/Oro/Satinado", "Mármol/Dorado", "Metal/Oro/Pulido", "Tela/Rojo/Oscuro", "Metal/Latón/Pulido", "Metal/Oro/Pulido", "Metal/Oro", "Hielo/Cristal", "Metal/Bronce"],
    ["Madera/Roble/Oscuro/Antiguo", "Vegetación/Musgo/Antiguo", "Piedra/Caliza/Antiguo", "Óxido/Hierro/Antiguo", "Tela/Naranja/Oscuro/Antiguo", "Hormigón/Tosco/Antiguo", "Metal/Bronce/Viejo", "Ladrillo/Antiguo/Viejo", "Hielo/Glaciar/Viejo", "Cuero/Marrón/Viejo"],
    ["Cerámica/Rojo/Muy Claro", "Plástico/Verde/Muy Claro/Pulido", "Cerámica/Amarillo/Claro", "Cerámica/Blanco", "Plástico/Morado/Claro/Pulido", "Cerámica/Rojo", "Cerámica/Amarillo", "Cerámica/Morado/Claro", "Cerámica/Azul/Claro", "Cerámica/Naranja/Claro"],
    ["Metal Cepillado/Titanio", "Neón/Verde/Oscuro", "Piedra/Lava", "Metal/Cromo/Pulido", "Tela/Blanco", "Plástico/Blanco/Pulido", "Neón/Azul", "Metal Cepillado/Plata", "Hielo/Glaciar/Pulido", "Plástico/Verde/Claro"],
  ];
  const TAMANOS = ["Diminuto", "Pequeño", "Normal", "Grande", "Enorme"];
  const ESCALAS = [0.5, 0.75, 1, 1.5, 2.2];
  const ESTILOS = ["Clásico", "Redondeado", "Bloques", "Caricatura"];

  // p(forma, x, y, z, ancho, alto, fondo, papel, rotX, rotY, rotZ)
  const p = (m, x, y, z, sx, sy, sz, papel, rx, ry, rz) => ({ m, x, y, z, sx, sy, sz, papel, rx: rx || 0, ry: ry || 0, rz: rz || 0 });
  const anillo = (n, radio, y, f) => { const r = []; for (let i = 0; i < n; ++i) { const a = (i / n) * TAU; r.push(f(Math.cos(a) * radio, y, Math.sin(a) * radio, a)); } return r; };

  // 32 familias. Cada una recibe la forma (0-7) y un generador aleatorio.
  const FAMILIAS = [
    ["Árbol", ["Pino", "Redondo", "Palmera", "Abeto", "Sauce", "Seco", "Frutal", "Bonsái"], (f, r) => {
      const h = 0.7 + r() * 0.6, o = [p("cylinder", 0, h / 2, 0, 0.2, h, 0.2, "madera")];
      if (f === 0 || f === 3) { const n = 2 + (f === 3 ? 2 : 1); for (let i = 0; i < n; ++i) o.push(p("cone", 0, h + 0.35 + i * 0.45, 0, 1.4 - i * 0.3, 0.8, 1.4 - i * 0.3, "hoja")); }
      else if (f === 2) { o.length = 0; for (let i = 0; i < 4; ++i) o.push(p("cylinder", i * 0.06, 0.3 + i * 0.5, 0, 0.18, 0.55, 0.18, "madera", 0, 0, -0.08 * i)); o.push(...anillo(6, 0.45, 2.1, (x, y, z, a) => p("sphere", x, y, z, 1, 0.15, 0.35, "hoja", 0, -a, 0.4))); }
      else if (f === 4) { o.push(p("sphere", 0, h + 0.6, 0, 1.4, 1, 1.4, "hoja"), ...anillo(8, 0.65, h + 0.2, (x, y, z) => p("cylinder", x, y, z, 0.12, 0.9, 0.12, "hoja"))); }
      else if (f === 5) { o.push(p("cylinder", 0.2, h + 0.2, 0, 0.1, 0.7, 0.1, "madera", 0, 0, -0.7), p("cylinder", -0.2, h + 0.1, 0, 0.08, 0.6, 0.08, "madera", 0, 0, 0.8)); }
      else if (f === 6) { o.push(p("sphere", 0, h + 0.55, 0, 1.3, 1.1, 1.3, "hoja"), ...anillo(5, 0.5, h + 0.55, (x, y, z) => p("sphere", x, y, z, 0.18, 0.18, 0.18, "tela"))); }
      else if (f === 7) { o[0] = p("cylinder", 0, 0.25, 0, 0.15, 0.5, 0.15, "madera", 0, 0, 0.2); o.push(p("cylinder", 0, 0.05, 0, 0.9, 0.1, 0.6, "piedra"), p("sphere", 0.15, 0.6, 0, 0.6, 0.3, 0.5, "hoja"), p("sphere", -0.2, 0.75, 0, 0.45, 0.25, 0.4, "hoja")); }
      else { o.push(p("sphere", 0, h + 0.5, 0, 1.3, 1.2, 1.3, "hoja"), p("sphere", 0.4, h + 0.3, 0.2, 0.7, 0.6, 0.7, "hoja"), p("sphere", -0.35, h + 0.35, -0.2, 0.7, 0.6, 0.7, "hoja")); }
      return o;
    }],
    ["Arbusto", ["Redondo", "Alargado", "Florido", "Bayas", "Seto", "Helecho", "Espinoso", "Doble"], (f, r) => {
      const o = [];
      const n = 3 + (f % 3);
      for (let i = 0; i < n; ++i) o.push(p(f === 4 ? "cube" : "sphere", (r() - 0.5) * 0.8, 0.3 + r() * 0.2, (r() - 0.5) * 0.5, 0.6 + r() * 0.3, f === 1 ? 0.9 : 0.55, 0.6, "hoja"));
      if (f === 2 || f === 3) for (let i = 0; i < 6; ++i) o.push(p("sphere", (r() - 0.5) * 0.9, 0.4 + r() * 0.3, (r() - 0.5) * 0.6, 0.12, 0.12, 0.12, f === 2 ? "tela" : "brillo"));
      if (f === 5) for (let i = 0; i < 7; ++i) o.push(p("cone", 0, 0.4, 0, 0.12, 0.8, 0.3, "hoja", 0.6, (i / 7) * TAU, 0));
      if (f === 6) for (let i = 0; i < 8; ++i) o.push(p("cone", (r() - 0.5) * 0.8, 0.55, (r() - 0.5) * 0.5, 0.06, 0.25, 0.06, "madera"));
      return o;
    }],
    ["Flor", ["Margarita", "Tulipán", "Girasol", "Rosa", "Campana", "Hongo", "Cactus", "Loto"], (f, r) => {
      const h = 0.5 + r() * 0.4, o = [p("cylinder", 0, h / 2, 0, 0.05, h, 0.05, "hoja")];
      if (f === 5) return [p("cylinder", 0, 0.2, 0, 0.18, 0.4, 0.18, "piedra"), p("sphere", 0, 0.45, 0, 0.7, 0.35, 0.7, "tela")];
      if (f === 6) return [p("cylinder", 0, 0.45, 0, 0.3, 0.9, 0.3, "hoja"), p("cylinder", 0.22, 0.5, 0, 0.12, 0.35, 0.12, "hoja", 0, 0, -0.9), p("cylinder", -0.2, 0.6, 0, 0.12, 0.3, 0.12, "hoja", 0, 0, 0.9), p("sphere", 0, 0.95, 0, 0.12, 0.12, 0.12, "tela")];
      if (f === 1) o.push(p("cone", 0, h + 0.12, 0, 0.3, 0.35, 0.3, "tela", Math.PI, 0, 0));
      else if (f === 4) o.push(p("cone", 0, h, 0.1, 0.25, 0.3, 0.25, "tela", Math.PI * 0.8, 0, 0));
      else {
        const n = f === 2 ? 12 : f === 7 ? 8 : 6, rad = f === 2 ? 0.28 : 0.18;
        o.push(...anillo(n, rad, h, (x, y, z, a) => p("sphere", x, y, z, f === 2 ? 0.22 : 0.18, 0.06, 0.12, f === 2 ? "brillo" : "tela", 0, -a, 0)));
        o.push(p("sphere", 0, h, 0, f === 2 ? 0.3 : 0.14, 0.1, f === 2 ? 0.3 : 0.14, f === 2 ? "madera" : "brillo"));
      }
      o.push(p("sphere", 0.08, h * 0.4, 0, 0.18, 0.04, 0.08, "hoja", 0, 0, 0.4));
      return o;
    }],
    ["Roca", ["Canto", "Peñasco", "Grupo", "Afilada", "Plana", "Arco", "Columna", "Cristal"], (f, r) => {
      if (f === 2) return [0, 1, 2, 3].map(() => p("sphere", (r() - 0.5) * 1.2, 0.25, (r() - 0.5) * 1.2, 0.4 + r() * 0.4, 0.3 + r() * 0.3, 0.4 + r() * 0.4, "piedra", r(), r(), r()));
      if (f === 3) return [p("cone", 0, 0.6, 0, 0.8, 1.2, 0.7, "piedra", 0, r(), 0.1), p("cone", 0.4, 0.35, 0.1, 0.4, 0.7, 0.4, "piedra", 0, 0, -0.2)];
      if (f === 4) return [p("cylinder", 0, 0.12, 0, 1.4, 0.25, 1.1, "piedra")];
      if (f === 5) return [p("cube", -0.6, 0.6, 0, 0.4, 1.2, 0.5, "piedra"), p("cube", 0.6, 0.6, 0, 0.4, 1.2, 0.5, "piedra"), p("cube", 0, 1.35, 0, 1.7, 0.35, 0.55, "piedra")];
      if (f === 6) return [p("cylinder", 0, 0.9, 0, 0.5, 1.8, 0.5, "piedra"), p("cube", 0, 1.85, 0, 0.7, 0.15, 0.7, "piedra")];
      if (f === 7) return [0, 1, 2, 3, 4].map((i) => p("cone", (r() - 0.5) * 0.4, 0.35, (r() - 0.5) * 0.4, 0.2, 0.7 + r() * 0.5, 0.2, "agua", (r() - 0.5) * 0.8, 0, (r() - 0.5) * 0.8));
      return [p("sphere", 0, 0.35 + f * 0.1, 0, 1 + f * 0.3, 0.7 + f * 0.25, 0.9 + f * 0.2, "piedra", 0, r() * 3, 0)];
    }],
    ["Colina", ["Suave", "Montaña", "Volcán", "Nevada", "Meseta", "Duna", "Doble", "Isla"], (f) => {
)NB",
R"NB(      if (f === 1 || f === 3) return [p("cone", 0, 1, 0, 3, 2, 3, "piedra"), ...(f === 3 ? [p("cone", 0, 1.6, 0, 1.2, 0.8, 1.2, "agua")] : [])];
      if (f === 2) return [p("cone", 0, 1, 0, 3, 2, 3, "piedra"), p("cylinder", 0, 1.95, 0, 0.7, 0.1, 0.7, "brillo")];
      if (f === 4) return [p("cylinder", 0, 0.6, 0, 3, 1.2, 2.5, "piedra"), p("cylinder", 0, 1.22, 0, 3, 0.05, 2.5, "hoja")];
      if (f === 5) return [p("sphere", 0, 0, 0, 4, 1.4, 2, "piedra")];
      if (f === 6) return [p("sphere", -0.8, 0, 0, 2.5, 2, 2.5, "hoja"), p("sphere", 0.9, 0, 0.3, 2, 1.4, 2, "hoja")];
      if (f === 7) return [p("cylinder", 0, 0.15, 0, 3.5, 0.3, 3.5, "agua"), p("sphere", 0, 0.2, 0, 2, 0.9, 2, "piedra"), p("cylinder", 0, 0.6, 0, 0.1, 0.8, 0.1, "madera"), p("sphere", 0, 1.05, 0, 0.6, 0.2, 0.6, "hoja")];
      return [p("sphere", 0, 0, 0, 3, 1.6, 3, "hoja")];
    }],
    ["Nube", ["Esponjosa", "Larga", "Pequeña", "Tormenta", "Algodón", "Plana", "Torre", "Corazón"], (f, r) => {
      if (f === 7) return [p("sphere", -0.3, 0.3, 0, 0.7, 0.7, 0.5, "piel"), p("sphere", 0.3, 0.3, 0, 0.7, 0.7, 0.5, "piel"), p("cone", 0, -0.15, 0, 1.1, 0.8, 0.5, "piel", Math.PI, 0, 0)];
      const n = f === 1 ? 6 : f === 2 ? 3 : f === 6 ? 5 : 4, o = [];
      for (let i = 0; i < n; ++i) o.push(p("sphere", f === 6 ? (r() - 0.5) * 0.4 : (i - (n - 1) / 2) * 0.55, f === 6 ? i * 0.45 : (r() - 0.5) * 0.3, (r() - 0.5) * 0.3,
                                           0.7 + r() * 0.4, f === 5 ? 0.35 : 0.6 + r() * 0.3, 0.6, f === 3 ? "piedra" : "agua"));
      if (f === 3) o.push(p("cone", 0, -0.6, 0, 0.15, 0.6, 0.15, "brillo", 0, 0, 0.4));
      return o;
    }],
    ["Casa", ["Cabaña", "Chalet", "Torre baja", "Granja", "Iglú", "Seta", "Moderna", "Tienda"], (f) => {
      if (f === 4) return [p("sphere", 0, 0, 0, 2, 1.8, 2, "agua"), p("cylinder", 0, 0.35, 0.9, 0.6, 0.7, 0.6, "agua", Math.PI / 2, 0, 0)];
      if (f === 5) return [p("cylinder", 0, 0.6, 0, 1.2, 1.2, 1.2, "piedra"), p("sphere", 0, 1.3, 0, 2.2, 1.2, 2.2, "tela"), p("cube", 0, 0.4, 0.6, 0.35, 0.6, 0.05, "madera")];
      if (f === 6) return [p("cube", 0, 0.6, 0, 2, 1.2, 1.5, "plastico"), p("cube", 0.4, 1.5, 0, 1.2, 0.6, 1.2, "metal"), p("cube", -0.3, 0.6, 0.76, 0.8, 0.6, 0.02, "agua")];
      if (f === 7) return [p("cone", 0, 0.7, 0, 2, 1.4, 2, "tela"), p("cylinder", 0, 1.5, 0, 0.05, 0.3, 0.05, "madera")];
      const ancho = f === 3 ? 2.2 : 1.6, alto = f === 2 ? 1.8 : 1.1;
      return [
        p("cube", 0, alto / 2, 0, ancho, alto, 1.4, f === 1 ? "piedra" : "madera"),
        p("cone", 0, alto + 0.45, 0, ancho * 1.25, 0.9, 1.7, "tejado", 0, Math.PI / 4, 0),
        p("cube", 0, 0.35, 0.71, 0.35, 0.7, 0.04, "madera"),
        p("cube", ancho * 0.28, alto * 0.6, 0.71, 0.3, 0.3, 0.04, "agua"),
        p("cube", ancho * 0.3, alto + 0.6, -0.2, 0.2, 0.6, 0.2, "piedra"),
      ];
    }],
    ["Torre", ["Castillo", "Faro", "Mago", "Vigía", "Reloj", "Antena", "Molino", "Pagoda"], (f) => {
      const o = [p("cylinder", 0, 1.5, 0, 1, 3, 1, f === 1 ? "plastico" : "piedra")];
      if (f === 0 || f === 3) o.push(...anillo(8, 0.5, 3.1, (x, y, z) => p("cube", x, y, z, 0.2, 0.3, 0.2, "piedra")));
      if (f === 1) o.push(p("cylinder", 0, 3.2, 0, 0.7, 0.4, 0.7, "agua"), p("cone", 0, 3.6, 0, 0.9, 0.5, 0.9, "tejado"), p("cylinder", 0, 1, 0, 1.02, 0.25, 1.02, "tela"));
      if (f === 2) o.push(p("cone", 0, 3.6, 0, 1.3, 1.3, 1.3, "tela"), p("sphere", 0, 4.3, 0, 0.2, 0.2, 0.2, "brillo"));
      if (f === 4) o.push(p("cylinder", 0, 2.4, 0.51, 0.6, 0.05, 0.6, "brillo", Math.PI / 2, 0, 0), p("cone", 0, 3.4, 0, 1.2, 0.8, 1.2, "tejado"));
      if (f === 5) { o[0] = p("cylinder", 0, 1.5, 0, 0.15, 3, 0.15, "metal"); o.push(p("sphere", 0, 3.1, 0, 0.3, 0.3, 0.3, "brillo"), p("ring", 0, 2, 0, 0.8, 0.8, 0.8, "metal", Math.PI / 2, 0, 0)); }
      if (f === 6) o.push(p("cone", 0, 3.4, 0, 1.2, 0.8, 1.2, "tejado"), ...[0, 1, 2, 3].map((i) => p("cube", 0, 2.6, 0.55, 0.15, 1.6, 0.04, "madera", 0, 0, i * Math.PI / 2)));
      if (f === 7) for (let i = 0; i < 4; ++i) o.push(p("cone", 0, 0.8 + i * 0.75, 0, 1.6 - i * 0.25, 0.3, 1.6 - i * 0.25, "tejado"));
      return o;
    }],
    ["Muralla", ["Recta", "Almenada", "Puerta", "Esquina", "Ruina", "Empalizada", "Muro bajo", "Arco"], (f, r) => {
      if (f === 5) return [0, 1, 2, 3, 4, 5].map((i) => p("cylinder", (i - 2.5) * 0.35, 0.6, 0, 0.3, 1.2 + r() * 0.2, 0.3, "madera"));
      if (f === 7) return [p("cube", -0.8, 0.8, 0, 0.5, 1.6, 0.5, "piedra"), p("cube", 0.8, 0.8, 0, 0.5, 1.6, 0.5, "piedra"), p("torus", 0, 1.5, 0, 1.6, 1.6, 1, "piedra")];
      const o = [p("cube", 0, f === 6 ? 0.3 : 0.75, 0, 2.4, f === 6 ? 0.6 : 1.5, 0.5, "piedra")];
      if (f === 1) for (let i = 0; i < 5; ++i) o.push(p("cube", (i - 2) * 0.5, 1.65, 0, 0.3, 0.3, 0.5, "piedra"));
      if (f === 2) o.push(p("cube", 0, 0.5, 0.26, 0.7, 1, 0.05, "madera"));
      if (f === 3) o.push(p("cube", 1, 0.75, 1, 0.5, 1.5, 2.4, "piedra"));
      if (f === 4) { o[0].sy = 0.9; o[0].y = 0.45; o.push(p("cube", 0.6, 1.1, 0, 0.6, 0.4, 0.5, "piedra", 0, 0, 0.2)); }
      return o;
    }],
    ["Valla", ["Madera", "Estacas", "Metal", "Piedra", "Cerca", "Rejas", "Bambú", "Seto"], (f) => {
      const o = [];
      for (let i = 0; i < 4; ++i) o.push(p(f === 3 ? "cube" : f === 2 || f === 5 ? "cylinder" : f === 1 ? "cone" : "cube", (i - 1.5) * 0.6, 0.45, 0,
                                          f === 5 || f === 2 ? 0.06 : 0.12, 0.9, 0.12, ["madera", "madera", "metal", "piedra", "madera", "metal", "madera", "hoja"][f]));
      if (f !== 1 && f !== 7) { o.push(p("cube", 0, 0.65, 0, 2.2, 0.08, 0.06, f === 2 || f === 5 ? "metal" : "madera")); o.push(p("cube", 0, 0.3, 0, 2.2, 0.08, 0.06, f === 2 || f === 5 ? "metal" : "madera")); }
      if (f === 7) return [p("cube", 0, 0.45, 0, 2.3, 0.9, 0.5, "hoja")];
      return o;
    }],
    ["Puente", ["Tablas", "Piedra", "Colgante", "Arco", "Tronco", "Metal", "Cristal", "Romano"], (f) => {
      if (f === 4) return [p("cylinder", 0, 0.2, 0, 0.4, 3, 0.4, "madera", 0, 0, Math.PI / 2)];
      const mat = ["madera", "piedra", "madera", "piedra", "madera", "metal", "agua", "piedra"][f];
      const o = [p("cube", 0, 0.5, 0, 3, 0.15, 1, mat)];
      if (f === 2) o.push(p("cylinder", 0, 0.9, 0.5, 0.03, 3, 0.03, "tela", 0, 0, Math.PI / 2), p("cylinder", 0, 0.9, -0.5, 0.03, 3, 0.03, "tela", 0, 0, Math.PI / 2));
      if (f === 3 || f === 7) o.push(p("torus", 0, 0.2, 0, 1.6, 1.6, 0.9, mat, 0, 0, 0));
      if (f === 0 || f === 5 || f === 6) for (const lado of [-0.5, 0.5]) o.push(p("cube", 0, 0.75, lado, 3, 0.05, 0.05, f === 0 ? "madera" : "metal"));
      if (f === 1 || f === 7) o.push(p("cube", -1.3, 0.25, 0, 0.4, 0.5, 1, mat), p("cube", 1.3, 0.25, 0, 0.4, 0.5, 1, mat));
      return o;
    }],
    ["Farola", ["Clásica", "Moderna", "Antorcha", "Doble", "Linterna", "Vela", "Neón", "Hoguera"], (f) => {
      if (f === 2) return [p("cylinder", 0, 0.5, 0, 0.08, 1, 0.08, "madera"), p("cone", 0, 1.05, 0, 0.2, 0.25, 0.2, "brillo", Math.PI, 0, 0)];
      if (f === 5) return [p("cylinder", 0, 0.2, 0, 0.15, 0.4, 0.15, "piel"), p("sphere", 0, 0.45, 0, 0.06, 0.12, 0.06, "brillo")];
      if (f === 7) return [...anillo(6, 0.3, 0.1, (x, y, z, a) => p("cylinder", x, y, z, 0.08, 0.6, 0.08, "madera", Math.PI / 2, -a, 0)), p("cone", 0, 0.35, 0, 0.4, 0.6, 0.4, "brillo")];
      if (f === 4) return [p("cube", 0, 0.25, 0, 0.3, 0.4, 0.3, "metal"), p("sphere", 0, 0.25, 0, 0.18, 0.25, 0.18, "brillo"), p("ring", 0, 0.55, 0, 0.2, 0.2, 0.2, "metal", Math.PI / 2, 0, 0)];
      const o = [p("cylinder", 0, 1.2, 0, 0.1, 2.4, 0.1, "metal"), p("cylinder", 0, 0.05, 0, 0.35, 0.1, 0.35, "metal")];
      if (f === 3) o.push(p("cube", 0, 2.3, 0, 0.9, 0.05, 0.05, "metal"), p("sphere", 0.45, 2.15, 0, 0.25, 0.25, 0.25, "brillo"), p("sphere", -0.45, 2.15, 0, 0.25, 0.25, 0.25, "brillo"));
      else o.push(p(f === 1 ? "cube" : "sphere", 0, 2.5, 0, f === 6 ? 0.2 : 0.35, f === 6 ? 0.6 : 0.35, f === 6 ? 0.2 : 0.35, "brillo"), p("cone", 0, 2.75, 0, 0.45, 0.2, 0.45, "metal"));
      return o;
    }],
    ["Caja", ["Madera", "Metal", "Regalo", "Cartón", "Sorpresa", "Bloque", "Pila", "Explosiva"], (f, r) => {
      if (f === 6) return [p("cube", 0, 0.4, 0, 0.8, 0.8, 0.8, "madera"), p("cube", 0.1, 1.2, 0, 0.8, 0.8, 0.8, "madera", 0, 0.3, 0), p("cube", -0.2, 2, 0.1, 0.8, 0.8, 0.8, "madera", 0, -0.2, 0)];
      const mat = ["madera", "metal", "tela", "piel", "brillo", "piedra", "madera", "tejado"][f];
      const o = [p("cube", 0, 0.4, 0, 0.8, 0.8, 0.8, mat)];
      if (f === 2) o.push(p("cube", 0, 0.4, 0, 0.82, 0.82, 0.12, "brillo"), p("cube", 0, 0.4, 0, 0.12, 0.82, 0.82, "brillo"), p("torus", 0, 0.85, 0, 0.3, 0.3, 0.3, "brillo", Math.PI / 2, 0, 0));
      if (f === 0 || f === 7) o.push(p("cube", 0, 0.4, 0.41, 0.8, 0.12, 0.02, "metal"), p("cube", 0, 0.4, -0.41, 0.8, 0.12, 0.02, "metal"));
      if (f === 4) o.push(p("sphere", 0, 0.4, 0.41, 0.2, 0.3, 0.05, "plastico"));
      if (f === 7) o.push(p("cylinder", 0, 0.9, 0, 0.03, 0.2, 0.03, "tela"));
      return o;
    }],
    ["Cofre", ["Tesoro", "Pirata", "Mágico", "Dorado", "Hielo", "Mímico", "Pequeño", "Real"], (f) => {
      const mat = ["madera", "madera", "tela", "brillo", "agua", "madera", "madera", "brillo"][f];
      const o = [p("cube", 0, 0.3, 0, 1, 0.6, 0.6, mat), p("cylinder", 0, 0.62, 0, 0.6, 1, 0.6, mat, 0, 0, Math.PI / 2),
                 p("cube", 0, 0.45, 0.31, 0.15, 0.2, 0.04, "brillo"), p("cube", -0.35, 0.45, 0, 0.06, 0.95, 0.62, "metal"), p("cube", 0.35, 0.45, 0, 0.06, 0.95, 0.62, "metal")];
      if (f === 5) o.push(p("cone", -0.2, 0.62, 0.3, 0.08, 0.15, 0.08, "piel", Math.PI, 0, 0), p("cone", 0.2, 0.62, 0.3, 0.08, 0.15, 0.08, "piel", Math.PI, 0, 0), p("sphere", -0.2, 0.95, 0.25, 0.12, 0.12, 0.12, "piel"), p("sphere", 0.2, 0.95, 0.25, 0.12, 0.12, 0.12, "piel"));
      if (f === 2 || f === 3 || f === 7) o.push(p("sphere", 0, 1.1, 0, 0.15, 0.15, 0.15, "brillo"));
      return o;
    }],
    ["Barril", ["Madera", "Metal", "Tóxico", "Agua", "Pólvora", "Vino", "Tumbado", "Pila"], (f) => {
      const mat = ["madera", "metal", "hoja", "agua", "tejado", "madera", "madera", "madera"][f];
      if (f === 7) return [p("cylinder", -0.35, 0.45, 0, 0.6, 0.9, 0.6, mat), p("cylinder", 0.35, 0.45, 0, 0.6, 0.9, 0.6, mat), p("cylinder", 0, 1.35, 0, 0.6, 0.9, 0.6, mat)];
      const o = [p("cylinder", 0, 0.5, 0, 0.7, 1, 0.7, mat), p("torus", 0, 0.2, 0, 0.72, 0.72, 0.4, "metal"), p("torus", 0, 0.8, 0, 0.72, 0.72, 0.4, "metal")];
      if (f === 6) o.forEach((q) => { q.rz = Math.PI / 2; const y = q.y; q.y = 0.35; q.x = y - 0.5; });
      if (f === 2) o.push(p("disc", 0, 0.6, 0.36, 0.3, 0.3, 0.3, "brillo"));
      return o;
    }],
    ["Moneda", ["Oro", "Plata", "Bronce", "Estrella", "Pila", "Gema", "Cuadrada", "Antigua"], (f) => {
      if (f === 4) return [0, 1, 2, 3].map((i) => p("cylinder", (i % 2) * 0.05, 0.05 + i * 0.1, 0, 0.6, 0.08, 0.6, "brillo"));
      if (f === 3) return [p("cylinder", 0, 0.5, 0, 0.6, 0.08, 0.6, "brillo", Math.PI / 2, 0, 0), p("cone", 0, 0.5, 0.05, 0.25, 0.25, 0.04, "tela", Math.PI / 2, 0, 0)];
      if (f === 6) return [p("cube", 0, 0.5, 0, 0.5, 0.5, 0.08, "brillo", 0, 0, Math.PI / 4)];
      return [p("cylinder", 0, 0.5, 0, 0.6, 0.08, 0.6, ["brillo", "metal", "madera", "brillo", "brillo", "agua", "brillo", "piedra"][f], Math.PI / 2, 0, 0),
              p("torus", 0, 0.5, 0, 0.55, 0.55, 0.3, "brillo", Math.PI / 2, 0, 0)];
    }],
    ["Gema", ["Diamante", "Rubí", "Esmeralda", "Zafiro", "Cristal", "Corazón", "Racimo", "Orbe"], (f, r) => {
      if (f === 7) return [p("sphere", 0, 0.5, 0, 0.6, 0.6, 0.6, "agua"), p("ring", 0, 0.5, 0, 0.8, 0.8, 0.8, "brillo", 0.4, 0, 0.2)];
      if (f === 6) return [0, 1, 2, 3, 4].map((i) => p("cone", (r() - 0.5) * 0.5, 0.3, (r() - 0.5) * 0.5, 0.2, 0.6, 0.2, "agua", (r() - 0.5), 0, (r() - 0.5)));
)NB",
R"NB(      if (f === 5) return [p("sphere", -0.14, 0.6, 0, 0.32, 0.32, 0.25, "tela"), p("sphere", 0.14, 0.6, 0, 0.32, 0.32, 0.25, "tela"), p("cone", 0, 0.38, 0, 0.5, 0.4, 0.25, "tela", Math.PI, 0, 0)];
      const mat = ["agua", "tela", "hoja", "plastico", "agua", "tela", "agua", "agua"][f];
      return [p("cone", 0, 0.65, 0, 0.6, 0.3, 0.6, mat), p("cone", 0, 0.3, 0, 0.6, 0.4, 0.6, mat, Math.PI, 0, 0)];
    }],
    ["Trofeo", ["Copa", "Estrella", "Medalla", "Corona", "Llave", "Escudo", "Espada", "Bandera"], (f) => {
      if (f === 0) return [p("cylinder", 0, 0.1, 0, 0.5, 0.2, 0.5, "piedra"), p("cylinder", 0, 0.35, 0, 0.1, 0.4, 0.1, "brillo"), p("cone", 0, 0.75, 0, 0.6, 0.5, 0.6, "brillo", Math.PI, 0, 0), p("torus", 0.32, 0.8, 0, 0.25, 0.25, 0.25, "brillo", Math.PI / 2, 0, 0), p("torus", -0.32, 0.8, 0, 0.25, 0.25, 0.25, "brillo", Math.PI / 2, 0, 0)];
      if (f === 1) return [0, 1, 2, 3, 4].map((i) => p("cone", 0, 0.6, 0, 0.18, 0.5, 0.1, "brillo", 0, 0, (i / 5) * TAU)).concat([p("sphere", 0, 0.6, 0, 0.25, 0.25, 0.12, "brillo")]);
      if (f === 2) return [p("cylinder", 0, 0.5, 0, 0.5, 0.06, 0.5, "brillo", Math.PI / 2, 0, 0), p("cube", 0, 0.95, 0, 0.2, 0.5, 0.02, "tela")];
      if (f === 3) return [p("cylinder", 0, 0.2, 0, 0.7, 0.3, 0.7, "brillo"), ...anillo(5, 0.32, 0.45, (x, y, z) => p("cone", x, y, z, 0.15, 0.3, 0.15, "brillo"))];
      if (f === 4) return [p("torus", 0, 0.8, 0, 0.35, 0.35, 0.5, "brillo", Math.PI / 2, 0, 0), p("cube", 0, 0.35, 0, 0.08, 0.6, 0.06, "brillo"), p("cube", 0.08, 0.15, 0, 0.12, 0.06, 0.06, "brillo")];
      if (f === 5) return [p("cylinder", 0, 0.5, 0, 0.8, 0.1, 0.9, "metal", Math.PI / 2, 0, 0), p("sphere", 0, 0.5, 0.06, 0.25, 0.25, 0.05, "brillo")];
      if (f === 6) return [p("cube", 0, 0.8, 0, 0.1, 1.2, 0.03, "metal"), p("cube", 0, 0.2, 0, 0.4, 0.06, 0.08, "brillo"), p("cylinder", 0, 0.05, 0, 0.06, 0.25, 0.06, "madera")];
      return [p("cylinder", 0, 0.8, 0, 0.04, 1.6, 0.04, "madera"), p("cube", 0.3, 1.4, 0, 0.6, 0.35, 0.02, "tela")];
    }],
    ["Vida", ["Corazón", "Poción", "Botiquín", "Fruta", "Manzana", "Seta", "Escudo", "Estrella"], (f) => {
      if (f === 0) return [p("sphere", -0.15, 0.6, 0, 0.35, 0.35, 0.3, "tela"), p("sphere", 0.15, 0.6, 0, 0.35, 0.35, 0.3, "tela"), p("cone", 0, 0.4, 0, 0.55, 0.4, 0.3, "tela", Math.PI, 0, 0)];
      if (f === 1) return [p("sphere", 0, 0.3, 0, 0.5, 0.5, 0.5, "agua"), p("cylinder", 0, 0.62, 0, 0.15, 0.25, 0.15, "agua"), p("cylinder", 0, 0.78, 0, 0.12, 0.08, 0.12, "madera")];
      if (f === 2) return [p("cube", 0, 0.25, 0, 0.6, 0.5, 0.4, "piel"), p("cube", 0, 0.25, 0.21, 0.3, 0.08, 0.02, "tela"), p("cube", 0, 0.25, 0.21, 0.08, 0.3, 0.02, "tela")];
      if (f === 3 || f === 4) return [p("sphere", 0, 0.3, 0, 0.55, 0.5, 0.55, f === 3 ? "piel" : "tela"), p("cylinder", 0, 0.6, 0, 0.03, 0.12, 0.03, "madera"), p("sphere", 0.08, 0.62, 0, 0.15, 0.04, 0.08, "hoja")];
      if (f === 5) return [p("cylinder", 0, 0.15, 0, 0.2, 0.3, 0.2, "piel"), p("sphere", 0, 0.35, 0, 0.6, 0.35, 0.6, "tela"), p("sphere", 0.15, 0.45, 0.15, 0.1, 0.06, 0.1, "piel")];
      if (f === 6) return [p("cylinder", 0, 0.4, 0, 0.6, 0.1, 0.7, "plastico", Math.PI / 2, 0, 0)];
      return [0, 1, 2, 3, 4].map((i) => p("cone", 0, 0.5, 0, 0.15, 0.4, 0.1, "brillo", 0, 0, (i / 5) * TAU));
    }],
    ["Plataforma", ["Hierba", "Piedra", "Nube", "Hielo", "Madera", "Metal", "Flotante", "Isla"], (f, r) => {
      if (f === 2) return [p("sphere", -0.6, 0.2, 0, 1, 0.5, 0.8, "agua"), p("sphere", 0.1, 0.25, 0, 1.2, 0.6, 0.9, "agua"), p("sphere", 0.7, 0.2, 0, 0.9, 0.5, 0.8, "agua")];
      if (f === 6 || f === 7) return [p("cylinder", 0, 0.15, 0, 2, 0.3, 2, "hoja"), p("cone", 0, -0.55, 0, 1.9, 1.2, 1.9, "piedra", Math.PI, 0, 0), ...(f === 7 ? [p("sphere", 0.4, 0.4, 0.3, 0.4, 0.3, 0.4, "hoja")] : [])];
      const mat = ["hoja", "piedra", "agua", "agua", "madera", "metal"][f];
      const o = [p("cube", 0, 0.2, 0, 2.4, 0.4, 1.2, f === 0 ? "piedra" : mat)];
      if (f === 0) o.push(p("cube", 0, 0.42, 0, 2.4, 0.06, 1.2, "hoja"));
      if (f === 4) for (let i = 0; i < 4; ++i) o.push(p("cube", (i - 1.5) * 0.6, 0.41, 0, 0.55, 0.02, 1.2, "madera"));
      return o;
    }],
    ["Trampa", ["Pinchos", "Sierra", "Lava", "Agujero", "Péndulo", "Martillo", "Mina", "Cañón"], (f) => {
      if (f === 0) { const o = [p("cube", 0, 0.05, 0, 1.2, 0.1, 1.2, "metal")]; for (let i = 0; i < 9; ++i) o.push(p("cone", ((i % 3) - 1) * 0.38, 0.3, (Math.floor(i / 3) - 1) * 0.38, 0.2, 0.4, 0.2, "metal")); return o; }
      if (f === 1) return [p("cylinder", 0, 0.5, 0, 0.9, 0.05, 0.9, "metal", Math.PI / 2, 0, 0), ...anillo(8, 0.45, 0.5, (x, y, z, a) => p("cone", x, z + 0.5, 0, 0.1, 0.15, 0.03, "metal", 0, 0, a - Math.PI / 2))];
      if (f === 2) return [p("cylinder", 0, 0.05, 0, 1.6, 0.1, 1.6, "brillo"), p("torus", 0, 0.05, 0, 1.7, 1.7, 0.5, "piedra")];
      if (f === 3) return [p("disc", 0, 0.01, 0, 1.4, 1.4, 1.4, "metal", -Math.PI / 2, 0, 0), p("torus", 0, 0.03, 0, 1.45, 1.45, 0.3, "piedra")];
      if (f === 4) return [p("cylinder", 0, 1.2, 0, 0.04, 1.6, 0.04, "metal"), p("sphere", 0, 0.35, 0, 0.5, 0.5, 0.5, "metal"), ...anillo(6, 0.25, 0.35, (x, y, z) => p("cone", x * 1.4, y, z * 1.4, 0.1, 0.15, 0.1, "metal", 0, 0, Math.atan2(z, x)))];
      if (f === 5) return [p("cylinder", 0, 0.8, 0, 0.08, 1.4, 0.08, "madera", 0, 0, 0.3), p("cube", 0.25, 1.5, 0, 0.6, 0.35, 0.35, "metal", 0, 0, 0.3)];
      if (f === 6) return [p("sphere", 0, 0.1, 0, 0.5, 0.2, 0.5, "metal"), p("sphere", 0, 0.22, 0, 0.1, 0.1, 0.1, "tejado")];
      return [p("cylinder", 0, 0.4, 0.2, 0.45, 1, 0.45, "metal", Math.PI / 2.6, 0, 0), p("cylinder", -0.35, 0.3, 0, 0.5, 0.1, 0.5, "madera", 0, 0, Math.PI / 2), p("cylinder", 0.35, 0.3, 0, 0.5, 0.1, 0.5, "madera", 0, 0, Math.PI / 2)];
    }],
    ["Trampolín", ["Muelle", "Seta", "Cama elástica", "Cohete", "Ventilador", "Rampa", "Tubo", "Portal"], (f) => {
      if (f === 0) return [p("cube", 0, 0.05, 0, 0.8, 0.1, 0.8, "metal"), p("torus", 0, 0.2, 0, 0.5, 0.5, 0.5, "metal"), p("torus", 0, 0.35, 0, 0.5, 0.5, 0.5, "metal"), p("cylinder", 0, 0.5, 0, 0.8, 0.08, 0.8, "plastico")];
      if (f === 1) return [p("cylinder", 0, 0.2, 0, 0.3, 0.4, 0.3, "piel"), p("sphere", 0, 0.45, 0, 1, 0.5, 1, "tela"), p("sphere", 0.2, 0.6, 0.2, 0.15, 0.08, 0.15, "piel")];
      if (f === 2) return [p("cylinder", 0, 0.4, 0, 1.6, 0.05, 1.6, "tela"), p("torus", 0, 0.4, 0, 1.7, 1.7, 0.3, "plastico"), ...anillo(6, 0.8, 0.2, (x, y, z) => p("cylinder", x, y, z, 0.05, 0.4, 0.05, "metal"))];
      if (f === 3) return [p("cylinder", 0, 0.1, 0, 0.8, 0.2, 0.8, "metal"), p("cone", 0, 0.35, 0, 0.5, 0.3, 0.5, "brillo")];
      if (f === 4) return [p("cylinder", 0, 0.1, 0, 0.9, 0.2, 0.9, "metal"), ...[0, 1, 2, 3].map((i) => p("cube", 0, 0.22, 0, 0.8, 0.02, 0.15, "plastico", 0, i * Math.PI / 4, 0))];
      if (f === 5) return [p("cube", 0, 0.3, 0, 1.2, 0.1, 1, "madera", 0, 0, 0.4), p("cube", 0.5, 0.25, 0, 0.1, 0.5, 1, "madera")];
      if (f === 6) return [p("cylinder", 0, 0.6, 0, 0.8, 1.2, 0.8, "hoja"), p("torus", 0, 1.2, 0, 0.85, 0.85, 0.5, "hoja")];
      return [p("ring", 0, 1, 0, 1.6, 1.6, 1.6, "brillo"), p("disc", 0, 1, 0, 1.5, 1.5, 1.5, "agua")];
    }],
    ["Mesa", ["Comedor", "Redonda", "Escritorio", "Picnic", "Café", "Taburete", "Banco", "Altar"], (f) => {
      if (f === 1 || f === 4) return [p("cylinder", 0, 0.75, 0, f === 4 ? 0.7 : 1.2, 0.06, f === 4 ? 0.7 : 1.2, "madera"), p("cylinder", 0, 0.38, 0, 0.1, 0.75, 0.1, "metal"), p("cylinder", 0, 0.02, 0, 0.5, 0.04, 0.5, "metal")];
      if (f === 5) return [p("cylinder", 0, 0.55, 0, 0.4, 0.06, 0.4, "tela"), ...anillo(3, 0.15, 0.27, (x, y, z) => p("cylinder", x, y, z, 0.04, 0.55, 0.04, "madera"))];
      if (f === 6) return [p("cube", 0, 0.45, 0, 1.6, 0.08, 0.4, "madera"), p("cube", -0.7, 0.22, 0, 0.08, 0.45, 0.35, "madera"), p("cube", 0.7, 0.22, 0, 0.08, 0.45, 0.35, "madera")];
      if (f === 7) return [p("cube", 0, 0.45, 0, 1.4, 0.9, 0.7, "piedra"), p("cube", 0, 0.92, 0, 1.5, 0.06, 0.8, "tela")];
      const o = [p("cube", 0, 0.75, 0, f === 2 ? 1.4 : 1.6, 0.08, f === 3 ? 1.2 : 0.9, "madera")];
      for (const [x, z] of [[-0.7, -0.35], [0.7, -0.35], [-0.7, 0.35], [0.7, 0.35]]) o.push(p("cube", x * (f === 2 ? 0.85 : 1), 0.37, z, 0.08, 0.75, 0.08, "madera"));
      if (f === 2) o.push(p("cube", 0.45, 0.55, 0, 0.5, 0.35, 0.8, "madera"));
      if (f === 3) o.push(p("cube", 0, 0.42, 0.75, 1.6, 0.06, 0.3, "madera"), p("cube", 0, 0.42, -0.75, 1.6, 0.06, 0.3, "madera"));
      return o;
    }],
    ["Silla", ["Simple", "Sillón", "Trono", "Taburete", "Mecedora", "Oficina", "Puff", "Banqueta"], (f) => {
      if (f === 6) return [p("sphere", 0, 0.3, 0, 0.8, 0.6, 0.8, "tela")];
      if (f === 3 || f === 7) return [p("cylinder", 0, 0.6, 0, 0.45, 0.08, 0.45, "tela"), ...anillo(4, 0.17, 0.3, (x, y, z) => p("cylinder", x, y, z, 0.04, 0.6, 0.04, "madera"))];
      if (f === 1) return [p("cube", 0, 0.25, 0, 1, 0.5, 0.9, "tela"), p("cube", 0, 0.7, -0.35, 1, 0.6, 0.2, "tela"), p("cube", 0.45, 0.5, 0, 0.15, 0.3, 0.9, "tela"), p("cube", -0.45, 0.5, 0, 0.15, 0.3, 0.9, "tela")];
      if (f === 5) return [p("cube", 0, 0.5, 0, 0.55, 0.08, 0.55, "plastico"), p("cube", 0, 0.85, -0.25, 0.5, 0.6, 0.06, "plastico"), p("cylinder", 0, 0.25, 0, 0.06, 0.45, 0.06, "metal"), ...anillo(5, 0.25, 0.03, (x, y, z) => p("cube", x / 2, y, z / 2, 0.3, 0.04, 0.05, "metal"))];
      const o = [p("cube", 0, 0.45, 0, 0.5, 0.06, 0.5, "madera"), p("cube", 0, f === 2 ? 1.2 : 0.8, -0.22, 0.5, f === 2 ? 1.4 : 0.7, 0.06, f === 2 ? "brillo" : "madera")];
      for (const [x, z] of [[-0.2, -0.2], [0.2, -0.2], [-0.2, 0.2], [0.2, 0.2]]) o.push(p("cube", x, 0.22, z, 0.05, 0.45, 0.05, "madera"));
      if (f === 4) o.push(p("torus", 0, 0.05, 0, 0.6, 0.6, 0.2, "madera", 0, 0, Math.PI / 2));
      if (f === 2) o.push(p("sphere", 0, 1.95, -0.22, 0.15, 0.15, 0.15, "tela"));
      return o;
    }],
    ["Cama", ["Simple", "Doble", "Litera", "Cuna", "Hamaca", "Futón", "Cama de perro", "Ataúd"], (f) => {
      if (f === 4) return [p("cylinder", -1, 0.6, 0, 0.06, 1.2, 0.06, "madera"), p("cylinder", 1, 0.6, 0, 0.06, 1.2, 0.06, "madera"), p("sphere", 0, 0.7, 0, 2, 0.15, 0.7, "tela")];
      if (f === 6) return [p("torus", 0, 0.1, 0, 1, 1, 0.8, "tela"), p("cylinder", 0, 0.05, 0, 0.8, 0.1, 0.8, "piel")];
      if (f === 7) return [p("cube", 0, 0.3, 0, 0.8, 0.6, 2, "madera"), p("cube", 0, 0.62, 0.3, 0.1, 0.02, 0.5, "brillo"), p("cube", 0, 0.62, 0.4, 0.4, 0.02, 0.1, "brillo")];
      const w = f === 1 ? 1.6 : f === 3 ? 0.7 : 1, o = [p("cube", 0, 0.25, 0, w, 0.3, f === 3 ? 1 : 2, "madera"), p("cube", 0, 0.45, 0.1, w * 0.95, 0.15, f === 3 ? 0.8 : 1.7, "tela"), p("cube", 0, 0.55, -0.75 * (f === 3 ? 0.5 : 1), w * 0.8, 0.12, 0.35, "piel")];
      if (f !== 5) o.push(p("cube", 0, 0.6, -1 * (f === 3 ? 0.5 : 1), w, 0.9, 0.08, "madera"));
      if (f === 2) o.push(p("cube", 0, 1.35, 0, w, 0.3, 2, "madera"), p("cube", 0, 1.55, 0.1, w * 0.95, 0.15, 1.7, "tela"));
      if (f === 5) o.forEach((q) => { q.y *= 0.4; });
      return o;
    }],
    ["Vehículo", ["Coche", "Camión", "Carreta", "Barco", "Avión", "Moto", "Tren", "Tanque"], (f) => {
      if (f === 3) return [p("cube", 0, 0.3, 0, 2, 0.5, 0.8, "madera"), p("cone", 1.1, 0.3, 0, 0.5, 0.5, 0.8, "madera", 0, 0, -Math.PI / 2), p("cylinder", 0, 1.1, 0, 0.06, 1.6, 0.06, "madera"), p("cube", 0.1, 1.2, 0, 0.04, 0.9, 0.8, "tela")];
      if (f === 4) return [p("cylinder", 0, 0.6, 0, 0.45, 2.2, 0.45, "plastico", 0, 0, Math.PI / 2), p("cube", 0, 0.65, 0, 0.5, 0.06, 2.6, "plastico"), p("cube", -0.95, 0.9, 0, 0.3, 0.5, 0.05, "plastico"), p("sphere", 0.7, 0.75, 0, 0.35, 0.25, 0.3, "agua")];
      if (f === 5) return [p("torus", -0.55, 0.3, 0, 0.55, 0.55, 0.6, "metal"), p("torus", 0.55, 0.3, 0, 0.55, 0.55, 0.6, "metal"), p("cube", 0, 0.55, 0, 0.9, 0.25, 0.25, "plastico"), p("cylinder", 0.45, 0.85, 0, 0.04, 0.5, 0.04, "metal", 0, 0, 0.3)];
      const largo = f === 1 || f === 6 ? 2.6 : 2;
)NB",
R"NB(      const o = [p("cube", 0, 0.5, 0, largo, 0.5, 1, f === 2 ? "madera" : f === 7 ? "hoja" : "plastico"), p("cube", f === 1 ? 0.8 : -0.1, 0.95, 0, f === 1 ? 0.8 : 1.1, 0.45, 0.9, f === 7 ? "hoja" : "agua")];
      for (const x of [-largo * 0.32, largo * 0.32]) for (const z of [-0.5, 0.5]) o.push(p("cylinder", x, 0.25, z, 0.5, 0.15, 0.5, f === 2 ? "madera" : "metal", Math.PI / 2, 0, 0));
      if (f === 7) o.push(p("cylinder", 0.9, 1, 0, 0.12, 1.2, 0.12, "metal", 0, 0, Math.PI / 2));
      if (f === 6) o.push(p("cylinder", 0.9, 1.1, 0, 0.25, 0.6, 0.25, "metal"));
      return o;
    }],
    ["Cohete", ["Clásico", "Espacial", "Juguete", "Misil", "Nave", "OVNI", "Satélite", "Cápsula"], (f) => {
      if (f === 5) return [p("sphere", 0, 0.5, 0, 2, 0.4, 2, "metal"), p("sphere", 0, 0.75, 0, 0.8, 0.6, 0.8, "agua"), ...anillo(6, 0.75, 0.45, (x, y, z) => p("sphere", x, y, z, 0.12, 0.12, 0.12, "brillo"))];
      if (f === 6) return [p("cube", 0, 0.8, 0, 0.5, 0.5, 0.5, "metal"), p("cube", 0.9, 0.8, 0, 1.2, 0.04, 0.5, "agua"), p("cube", -0.9, 0.8, 0, 1.2, 0.04, 0.5, "agua"), p("cone", 0, 1.2, 0, 0.4, 0.3, 0.4, "brillo", Math.PI, 0, 0)];
      if (f === 7) return [p("cone", 0, 0.6, 0, 1.2, 1.2, 1.2, "metal"), p("disc", 0, 0.7, 0.4, 0.3, 0.3, 0.3, "agua")];
      if (f === 4) return [p("sphere", 0, 0.5, 0, 0.6, 0.5, 2, "metal"), p("cube", 0, 0.45, -0.3, 2, 0.06, 0.7, "metal"), p("sphere", 0, 0.7, 0.4, 0.35, 0.25, 0.5, "agua")];
      const h = f === 3 ? 2 : 1.6;
      return [p("cylinder", 0, 0.3 + h / 2, 0, 0.6, h, 0.6, f === 3 ? "metal" : "plastico"), p("cone", 0, 0.3 + h + 0.3, 0, 0.6, 0.6, 0.6, "tejado"),
              p("disc", 0, 0.3 + h * 0.65, 0.31, 0.28, 0.28, 0.28, "agua"), ...anillo(3, 0.35, 0.45, (x, y, z, a) => p("cube", x, y, z, 0.05, 0.6, 0.4, "tejado", 0, -a, 0)),
              p("cone", 0, 0.15, 0, 0.35, 0.3, 0.35, "brillo", Math.PI, 0, 0)];
    }],
    ["Robot", ["Clásico", "Redondo", "Gigante", "Araña", "Dron", "Mascota", "Guardián", "Mini"], (f) => {
      if (f === 3) return [p("sphere", 0, 0.6, 0, 0.8, 0.5, 0.8, "metal"), ...anillo(6, 0.5, 0.3, (x, y, z, a) => p("cylinder", x, y, z, 0.05, 0.7, 0.05, "metal", 0, -a, 0.8)), p("sphere", 0, 0.7, 0.35, 0.15, 0.15, 0.1, "brillo")];
      if (f === 4) return [p("sphere", 0, 1, 0, 0.6, 0.3, 0.6, "metal"), ...[0, 1, 2, 3].map((i) => p("disc", Math.cos(i * Math.PI / 2 + 0.78) * 0.5, 1.12, Math.sin(i * Math.PI / 2 + 0.78) * 0.5, 0.4, 0.4, 0.4, "plastico", -Math.PI / 2, 0, 0)), p("sphere", 0, 0.95, 0.28, 0.12, 0.12, 0.08, "brillo")];
      if (f === 1 || f === 5) return [p("sphere", 0, 0.5, 0, 0.8, 0.8, 0.8, "metal"), p("sphere", 0, 1.05, 0, 0.55, 0.5, 0.55, "metal"), p("disc", -0.12, 1.08, 0.27, 0.12, 0.12, 0.12, "brillo"), p("disc", 0.12, 1.08, 0.27, 0.12, 0.12, 0.12, "brillo"), p("cylinder", 0, 1.38, 0, 0.03, 0.2, 0.03, "metal"), p("sphere", 0, 1.5, 0, 0.08, 0.08, 0.08, "tela")];
      const k = f === 2 ? 1.8 : f === 7 ? 0.6 : 1;
      const o = [p("cube", 0, 0.9 * k, 0, 0.7 * k, 0.8 * k, 0.45 * k, "metal"), p("cube", 0, 1.55 * k, 0, 0.5 * k, 0.4 * k, 0.4 * k, "metal"),
                 p("cube", -0.12 * k, 1.58 * k, 0.21 * k, 0.1 * k, 0.08 * k, 0.02, "brillo"), p("cube", 0.12 * k, 1.58 * k, 0.21 * k, 0.1 * k, 0.08 * k, 0.02, "brillo"),
                 p("cube", -0.2 * k, 0.25 * k, 0, 0.18 * k, 0.5 * k, 0.2 * k, "metal"), p("cube", 0.2 * k, 0.25 * k, 0, 0.18 * k, 0.5 * k, 0.2 * k, "metal"),
                 p("cube", -0.45 * k, 0.9 * k, 0, 0.15 * k, 0.6 * k, 0.15 * k, "plastico"), p("cube", 0.45 * k, 0.9 * k, 0, 0.15 * k, 0.6 * k, 0.15 * k, "plastico")];
      if (f === 6) o.push(p("cylinder", 0, 0.9, 0.25, 0.4, 0.05, 0.4, "brillo", Math.PI / 2, 0, 0));
      return o;
    }],
    ["Personaje", ["Muñeco", "Ardilla", "Gato", "Conejo", "Pingüino", "Oso", "Pájaro", "Rana"], (f) => {
      const o = [p("sphere", 0, 0.45, 0, 0.7, 0.8, 0.6, "piel"), p("sphere", 0, 1.05, 0, 0.6, 0.55, 0.55, "piel"),
                 p("sphere", -0.12, 1.1, 0.25, 0.1, 0.1, 0.06, "tela"), p("sphere", 0.12, 1.1, 0.25, 0.1, 0.1, 0.06, "tela")];
      if (f === 1) o.push(p("cone", -0.18, 1.35, 0, 0.12, 0.2, 0.08, "piel"), p("cone", 0.18, 1.35, 0, 0.12, 0.2, 0.08, "piel"), p("sphere", 0, 0.7, -0.4, 0.4, 0.9, 0.35, "madera", -0.4, 0, 0));
      if (f === 2) o.push(p("cone", -0.18, 1.35, 0, 0.18, 0.22, 0.1, "piel"), p("cone", 0.18, 1.35, 0, 0.18, 0.22, 0.1, "piel"), p("cylinder", 0.15, 0.4, -0.35, 0.06, 0.7, 0.06, "piel", -0.6, 0, 0));
      if (f === 3) o.push(p("sphere", -0.1, 1.5, 0, 0.12, 0.45, 0.08, "piel"), p("sphere", 0.1, 1.5, 0, 0.12, 0.45, 0.08, "piel"), p("sphere", 0, 0.3, -0.33, 0.2, 0.2, 0.2, "agua"));
      if (f === 4) o.push(p("sphere", 0, 0.5, 0.15, 0.5, 0.6, 0.4, "agua"), p("cone", 0, 1, 0.33, 0.1, 0.15, 0.1, "brillo", Math.PI / 2, 0, 0));
      if (f === 5) o.push(p("sphere", -0.22, 1.3, 0, 0.18, 0.18, 0.1, "piel"), p("sphere", 0.22, 1.3, 0, 0.18, 0.18, 0.1, "piel"), p("sphere", 0, 1, 0.27, 0.2, 0.15, 0.1, "madera"));
      if (f === 6) o.push(p("cone", 0, 1.02, 0.35, 0.1, 0.2, 0.1, "brillo", Math.PI / 2, 0, 0), p("sphere", 0.38, 0.55, 0, 0.1, 0.5, 0.3, "tela", 0, 0, -0.4), p("sphere", -0.38, 0.55, 0, 0.1, 0.5, 0.3, "tela", 0, 0, 0.4));
      if (f === 7) { o[1] = p("sphere", 0, 0.85, 0.05, 0.8, 0.45, 0.6, "hoja"); o[0].papel = "hoja"; o[2].y = o[3].y = 1.08; o[2].z = o[3].z = 0.1; }
      if (f === 0) o.push(p("sphere", 0, 0.9, 0.3, 0.06, 0.06, 0.06, "tela"), p("cylinder", 0, 1.35, 0, 0.5, 0.06, 0.5, "tela"), p("cylinder", 0, 1.5, 0, 0.32, 0.3, 0.32, "tela"));
      return o;
    }],
    ["Enemigo", ["Slime", "Fantasma", "Murciélago", "Calavera", "Pulpo", "Ojo", "Golem", "Abeja"], (f) => {
      if (f === 0) return [p("sphere", 0, 0.35, 0, 0.9, 0.7, 0.9, "hoja"), p("sphere", -0.15, 0.45, 0.35, 0.14, 0.18, 0.06, "metal"), p("sphere", 0.15, 0.45, 0.35, 0.14, 0.18, 0.06, "metal")];
      if (f === 1) return [p("sphere", 0, 0.9, 0, 0.8, 0.8, 0.8, "piel"), p("cone", 0, 0.45, 0, 0.8, 0.6, 0.8, "piel", Math.PI, 0, 0), p("sphere", -0.15, 0.95, 0.35, 0.12, 0.18, 0.05, "metal"), p("sphere", 0.15, 0.95, 0.35, 0.12, 0.18, 0.05, "metal")];
      if (f === 2) return [p("sphere", 0, 1, 0, 0.4, 0.4, 0.4, "tela"), p("cone", -0.45, 1.05, 0, 0.6, 0.06, 0.4, "tela", 0, 0, Math.PI / 2), p("cone", 0.45, 1.05, 0, 0.6, 0.06, 0.4, "tela", 0, 0, -Math.PI / 2)];
      if (f === 3) return [p("sphere", 0, 0.9, 0, 0.7, 0.65, 0.65, "piel"), p("cube", 0, 0.55, 0.1, 0.4, 0.2, 0.4, "piel"), p("sphere", -0.15, 0.95, 0.27, 0.16, 0.16, 0.1, "metal"), p("sphere", 0.15, 0.95, 0.27, 0.16, 0.16, 0.1, "metal")];
      if (f === 4) return [p("sphere", 0, 1, 0, 0.8, 0.8, 0.8, "tela"), ...anillo(6, 0.3, 0.4, (x, y, z, a) => p("cylinder", x * 1.3, y, z * 1.3, 0.08, 0.6, 0.08, "tela", Math.sin(a) * 0.5, 0, -Math.cos(a) * 0.5))];
      if (f === 5) return [p("sphere", 0, 1, 0, 0.8, 0.8, 0.8, "piel"), p("sphere", 0, 1, 0.3, 0.4, 0.4, 0.3, "agua"), p("sphere", 0, 1, 0.42, 0.18, 0.18, 0.1, "metal")];
      if (f === 6) return [p("cube", 0, 0.9, 0, 1, 1, 0.7, "piedra"), p("cube", 0, 1.65, 0, 0.6, 0.5, 0.5, "piedra"), p("cube", -0.7, 0.8, 0, 0.35, 0.9, 0.35, "piedra"), p("cube", 0.7, 0.8, 0, 0.35, 0.9, 0.35, "piedra"), p("cube", 0, 1.7, 0.26, 0.35, 0.08, 0.02, "brillo")];
      return [p("sphere", 0, 1, 0, 0.5, 0.45, 0.6, "brillo"), p("sphere", 0, 1, -0.2, 0.45, 0.4, 0.3, "plastico"), p("sphere", 0, 1.2, -0.05, 0.4, 0.05, 0.25, "agua", 0, 0, 0.3)];
    }],
    ["Planeta", ["Tierra", "Anillos", "Luna", "Sol", "Gaseoso", "Helado", "Volcánico", "Con lunas"], (f, r) => {
      const mat = ["agua", "piedra", "piedra", "brillo", "tela", "agua", "piedra", "hoja"][f];
      const o = [p("sphere", 0, 1, 0, 2, 2, 2, mat)];
      if (f === 0) o.push(p("sphere", 0.3, 1.2, 0.4, 1.2, 1, 1.2, "hoja"), p("sphere", -0.4, 0.8, 0.5, 0.9, 0.7, 0.8, "hoja"));
      if (f === 1) o.push(p("ring", 0, 1, 0, 3.2, 3.2, 3.2, "brillo", 0.4, 0, 0.2), p("ring", 0, 1, 0, 2.8, 2.8, 2.8, "tela", 0.4, 0, 0.2));
      if (f === 2) for (let i = 0; i < 5; ++i) o.push(p("sphere", (r() - 0.5) * 1.4, 1 + (r() - 0.5) * 1.4, 0.85, 0.35, 0.35, 0.15, "metal"));
      if (f === 7) o.push(p("sphere", 1.6, 1.4, 0, 0.4, 0.4, 0.4, "piedra"), p("sphere", -1.5, 0.6, 0.5, 0.3, 0.3, 0.3, "piedra"));
      return o;
    }],
  ];

  const objetosCat = catalogo([
    { v: FAMILIAS.map((f) => f[0]) },
    { v: ["A", "B", "C", "D", "E", "F", "G", "H"] },   // se sustituye por los nombres de cada familia
    { v: TEMAS }, { v: TAMANOS, def: 2 }, { v: ESTILOS },
  ]);
  // Nombres de forma propios de cada familia.
  objetosCat.nombre = (id) => {
    const [f, k, t, z, e] = objetosCat.decode(id);
    return [FAMILIAS[f][0], FAMILIAS[f][1][k], TEMAS[t], TAMANOS[z], ESTILOS[e]].join("/");
  };
  const buscarBase = objetosCat.buscar;
  objetosCat.buscar = (q) => {
    if (typeof q === "number") return buscarBase(q);
    const id = buscarBase(q);
    // Afinar la forma con los nombres propios de la familia.
    const tk = new Set(palabras(q));
    const idx = id === null ? [0, 0, 0, 2, 0] : objetosCat.decode(id);
    let mejorF = -1, mejorK = -1, pts = 0;
    FAMILIAS.forEach((fam, fi) => fam[1].forEach((nombre, ki) => {
      const ws = palabras(nombre);
      const famOk = palabras(fam[0]).every((w) => tk.has(w));
      if (ws.every((w) => tk.has(w)) && ws.length + (famOk ? 2 : 0) > pts) { mejorF = fi; mejorK = ki; pts = ws.length + (famOk ? 2 : 0); }
    }));
    if (mejorF >= 0 && (id === null || pts > 2 || idx[0] === mejorF)) { idx[0] = mejorF; idx[1] = mejorK; return objetosCat.encode(idx); }
    return id;
  };
  objetosCat.find = objetosCat.buscar;

  const matCache = new Map();
  const material = (n) => { if (!matCache.has(n)) matCache.set(n, materials.find(n) ?? 0); return matCache.get(n); };

  // Rotacion Euler (X, luego Y, luego Z) igual que el motor.
  function rotar(v, rx, ry, rz) {
    let [x, y, z] = v;
    let c = Math.cos(rx), s = Math.sin(rx); [y, z] = [y * c - z * s, y * s + z * c];
    c = Math.cos(ry); s = Math.sin(ry); [x, z] = [x * c + z * s, -x * s + z * c];
    c = Math.cos(rz); s = Math.sin(rz); [x, y] = [x * c - y * s, x * s + y * c];
    return [x, y, z];
  }

  class Grupo {
    constructor(nombre, partes) {
      this.nombre = nombre;
      this.partes = partes;
      this.x = 0; this.y = 0; this.z = 0;
      this.rx = 0; this.ry = 0; this.rz = 0;
      this.sx = 1; this.sy = 1; this.sz = 1;
      this.cuerpo = null;
      const self = this;
      const vec = (a, b, c) => ({
        get x() { return self[a]; }, set x(v) { self[a] = v; self.aplicar(); },
        get y() { return self[b]; }, set y(v) { self[b] = v; self.aplicar(); },
        get z() { return self[c]; }, set z(v) { self[c] = v; self.aplicar(); },
        set(x, y, z) { self[a] = x; self[b] = y; self[c] = z; self.aplicar(); return this; },
        toArray() { return [self[a], self[b], self[c]]; },
      });
      this.position = vec("x", "y", "z");
      this.rotation = vec("rx", "ry", "rz");
      this.scale = vec("sx", "sy", "sz");
    }
    aplicar() {
      for (const q of this.partes) {
        const l = rotar([q.x * this.sx, q.y * this.sy, q.z * this.sz], this.rx, this.ry, this.rz);
        q.e.setPosition(this.x + l[0], this.y + l[1], this.z + l[2]);
        q.e.setRotation(q.rx + this.rx, q.ry + this.ry, q.rz + this.rz);
        q.e.setScale(q.sx * this.sx, q.sy * this.sy, q.sz * this.sz);
      }
      return this;
    }
    setPosition(x, y, z) { this.x = x; this.y = y; this.z = z; return this.aplicar(); }
    setRotation(x, y, z) { this.rx = x; this.ry = y; this.rz = z; return this.aplicar(); }
    setScale(x, y, z) { if (y === undefined) { y = x; z = x; } this.sx = x; this.sy = y; this.sz = z === undefined ? 1 : z; return this.aplicar(); }
    setColor(r, gg, b) { for (const q of this.partes) q.e.setColor(r, gg, b); return this; }
    set visible(v) { for (const q of this.partes) q.e.visible = v; }
    get visible() { return this.partes.length ? this.partes[0].e.visible : false; }
)NB",
R"NB(    set alpha(v) { for (const q of this.partes) q.e.alpha = v; }
    get alpha() { return this.partes.length ? this.partes[0].e.alpha : 1; }
    get entidades() { return this.partes.map((q) => q.e); }
    // Fisica del grupo completo (una caja que lo envuelve).
    addBody(opts) {
      let mn = [1e9, 1e9, 1e9], mx = [-1e9, -1e9, -1e9];
      for (const q of this.partes) {
        const hx = q.sx / 2, hy = q.sy / 2, hz = q.sz / 2;
        mn = [Math.min(mn[0], q.x - hx), Math.min(mn[1], q.y - hy), Math.min(mn[2], q.z - hz)];
        mx = [Math.max(mx[0], q.x + hx), Math.max(mx[1], q.y + hy), Math.max(mx[2], q.z + hz)];
      }
      const c = [(mn[0] + mx[0]) / 2, (mn[1] + mx[1]) / 2, (mn[2] + mx[2]) / 2];
      this.cuerpo = scene.create("cube", { visible: false, position: [this.x + c[0] * this.sx, this.y + c[1] * this.sy, this.z + c[2] * this.sz],
                                           scale: [(mx[0] - mn[0]) * this.sx, (mx[1] - mn[1]) * this.sy, (mx[2] - mn[2]) * this.sz] });
      this.centro = c;
      this.body = this.cuerpo.addBody(Object.assign({ shape: "box" }, opts || {}));
      grupos.add(this);
      return this.body;
    }
    onCollide(fn) { if (this.cuerpo) this.cuerpo.onCollide(fn); return this; }
    destroy() { for (const q of this.partes) q.e.destroy(); this.partes = []; if (this.cuerpo) this.cuerpo.destroy(); grupos.delete(this); }
    distanceTo(o) { const p2 = o.position; return Math.hypot(this.x - p2.x, this.y - p2.y, this.z - p2.z); }
  }
  const grupos = new Set();

  function crearObjeto(que, opts) {
    opts = opts || {};
    const id = resolver(objetosCat, que, "Objeto");
    const [f, k, t, z, e] = objetosCat.decode(id);
    const partes = FAMILIAS[f][2](k, rng(f * 8 + k)).filter(Boolean);
    const esc = ESCALAS[z], estilo = ESTILOS[e];
    let alto = 0;
    for (const q of partes) alto = Math.max(alto, q.y + q.sy / 2);
    const g2 = new Grupo(objetosCat.nombre(id), []);
    for (const q of partes) {
      let m = q.m;
      if (estilo === "Redondeado" && (m === "cube" || m === "cone")) m = "sphere";
      if (estilo === "Bloques" && (m === "sphere" || m === "cylinder" || m === "cone" || m === "torus")) m = "cube";
      let f2 = 1;
      if (estilo === "Caricatura") f2 = q.y > alto * 0.55 ? 1.25 : 0.9;
      const ent = scene.create(m, { material: material(MAT[t][PAPELES.indexOf(q.papel)] || "Plástico/Blanco"), angle: 360 });
      g2.partes.push({ e: ent, x: q.x * esc, y: q.y * esc * (estilo === "Caricatura" && f2 > 1 ? 1.08 : 1), z: q.z * esc,
                       sx: q.sx * esc * f2, sy: q.sy * esc * f2, sz: q.sz * esc * f2, rx: q.rx, ry: q.ry, rz: q.rz });
    }
    if (opts.position) { g2.x = opts.position[0]; g2.y = opts.position[1]; g2.z = opts.position[2]; }
    if (opts.rotation) { g2.rx = opts.rotation[0]; g2.ry = opts.rotation[1]; g2.rz = opts.rotation[2]; }
    if (opts.scale !== undefined) { if (typeof opts.scale === "number") g2.sx = g2.sy = g2.sz = opts.scale; else [g2.sx, g2.sy, g2.sz] = opts.scale; }
    g2.aplicar();
    if (opts.color) g2.setColor(...opts.color);
    if (opts.body) g2.addBody(opts.body === true ? {} : opts.body);
    if (opts.animation) animar(g2, opts.animation);
    return g2;
  }

  // ===========================================================================
  // ANIMACIONES (48 movimientos x 8 velocidades x 6 intensidades x 5 curvas)
  // ===========================================================================
  const VELOCIDADES = ["Muy lenta", "Lenta", "Tranquila", "Normal", "Ágil", "Rápida", "Muy rápida", "Frenética"];
  const VEL = [0.25, 0.5, 0.75, 1, 1.5, 2, 3, 5];
  const INTENSIDADES = ["Sutil", "Suave", "Media", "Fuerte", "Intensa", "Extrema"];
  const INT = [0.25, 0.5, 1, 1.6, 2.4, 3.5];
  const CURVAS = ["Seno", "Triangular", "Pausada", "Rebote", "Elástica"];
  const ONDA = [
    (x) => Math.sin(TAU * x),
    (x) => 1 - 4 * Math.abs((((x + 0.25) % 1) + 1) % 1 - 0.5),
    (x) => Math.tanh(3 * Math.sin(TAU * x)) / Math.tanh(3),
    (x) => Math.abs(Math.sin(Math.PI * x)) * 2 - 1,
    (x) => Math.sin(TAU * x) * 0.8 + Math.sin(TAU * 3 * x) * 0.25,
  ];
  // Cada movimiento: (t, a, w) => { p: [dx,dy,dz], r: [rx,ry,rz], s: [mx,my,mz], tinte, visible, alpha }. "una" = una sola vez (segundos).
  const MOV = [
    ["Girar", (t, a) => ({ r: [0, t * TAU * 0.5 * a, 0] })],
    ["Girar en X", (t, a) => ({ r: [t * TAU * 0.5 * a, 0, 0] })],
    ["Girar en Z", (t, a) => ({ r: [0, 0, t * TAU * 0.5 * a] })],
    ["Flotar", (t, a, w) => ({ p: [0, w(t * 0.5) * 0.25 * a, 0] })],
    ["Rebotar", (t, a) => ({ p: [0, Math.abs(Math.sin(Math.PI * t)) * 0.6 * a, 0] })],
    ["Latir", (t, a, w) => { const k = 1 + Math.max(0, w(t)) * 0.12 * a; return { s: [k, k, k] }; }],
    ["Respirar", (t, a, w) => ({ s: [1 - w(t * 0.4) * 0.03 * a, 1 + w(t * 0.4) * 0.06 * a, 1 - w(t * 0.4) * 0.03 * a] })],
    ["Balancear", (t, a, w) => ({ r: [0, 0, w(t * 0.5) * 0.25 * a] })],
    ["Cabecear", (t, a, w) => ({ r: [w(t * 0.5) * 0.2 * a, 0, 0] })],
    ["Temblar", (t, a) => ({ p: [Math.sin(t * 91) * 0.03 * a, Math.sin(t * 73) * 0.02 * a, Math.sin(t * 57) * 0.03 * a] })],
    ["Orbitar", (t, a) => ({ p: [Math.cos(t * TAU * 0.3) * 0.8 * a, 0, Math.sin(t * TAU * 0.3) * 0.8 * a] })],
    ["Ocho", (t, a) => ({ p: [Math.sin(t * TAU * 0.3) * 0.8 * a, 0, Math.sin(t * TAU * 0.6) * 0.4 * a] })],
    ["Saltar", (t, a) => { const f = t % 1; return { p: [0, 4 * f * (1 - f) * 0.8 * a, 0], s: f < 0.08 ? [1.15, 0.8, 1.15] : [1, 1, 1] }; }],
    ["Aplastar", (t, a, w) => { const k = w(t) * 0.15 * a; return { s: [1 + k, 1 - k, 1 + k] }; }],
    ["Gelatina", (t, a) => { const k = Math.sin(t * TAU * 1.5) * Math.exp(-((t % 1.5) * 2)) * 0.25 * a; return { s: [1 + k, 1 - k, 1 + k] }; }],
    ["Parpadear", (t) => ({ visible: Math.sin(t * TAU * 2) > -0.3 })],
    ["Desvanecer", (t, a, w) => ({ alpha: Math.max(0, Math.min(1, 0.6 + w(t * 0.5) * 0.4 * Math.min(1, a))) })],
    ["Aparecer", (t) => { const k = anim.ease.outBack(Math.min(1, t * 2)); return { s: [k, k, k], una: 0.6 }; }],
    ["Desaparecer", (t) => { const k = 1 - anim.ease.inBack(Math.min(1, t * 2)); return { s: [Math.max(0.001, k), Math.max(0.001, k), Math.max(0.001, k)], una: 0.5, visibleFinal: false }; }],
    ["Crecer", (t, a) => { const k = 1 + anim.ease.outElastic(Math.min(1, t)) * 0.5 * a; return { s: [k, k, k], una: 1 }; }],
    ["Encoger", (t, a) => { const k = Math.max(0.05, 1 - anim.ease.outCubic(Math.min(1, t)) * 0.5 * a); return { s: [k, k, k], una: 1 }; }],
    ["Caer", (t, a) => ({ p: [0, (1 - anim.ease.outBounce(Math.min(1, t))) * 3 * a, 0], una: 1 })],
    ["Lanzar", (t, a) => ({ p: [0, Math.max(0, 4 * Math.min(1, t) * (1 - Math.min(1, t))) * 2 * a, 0], una: 1 })],
    ["Péndulo", (t, a) => ({ r: [0, 0, Math.sin(t * TAU * 0.5) * 0.6 * a] })],
    ["Hélice", (t, a) => ({ r: [0, t * TAU * 3 * a, 0] })],
    ["Moneda", (t, a) => ({ r: [0, t * TAU * 0.7, 0], p: [0, Math.sin(t * TAU * 0.5) * 0.15 * a, 0] })],
    ["Hoja que cae", (t, a) => ({ p: [Math.sin(t * TAU * 0.4) * 0.6 * a, -((t * 0.4) % 3) * a, 0], r: [0, 0, Math.sin(t * TAU * 0.4) * 0.6] })],
    ["Ola", (t, a, w) => ({ p: [0, w(t * 0.5 + 0.1) * 0.2 * a, 0], r: [w(t * 0.5) * 0.1 * a, 0, w(t * 0.5 + 0.25) * 0.1 * a] })],
    ["Zigzag", (t, a) => ({ p: [ONDA[1](t * 0.5) * 0.8 * a, 0, 0] })],
    ["Ir y volver X", (t, a, w) => ({ p: [w(t * 0.3) * 1.5 * a, 0, 0] })],
    ["Ir y volver Y", (t, a, w) => ({ p: [0, (w(t * 0.3) + 1) * 0.75 * a, 0] })],
    ["Ir y volver Z", (t, a, w) => ({ p: [0, 0, w(t * 0.3) * 1.5 * a] })],
    ["Espiral", (t, a) => { const f = (t * 0.25) % 1; return { p: [Math.cos(f * TAU * 3) * 0.6 * a, f * 2 * a, Math.sin(f * TAU * 3) * 0.6 * a] }; }],
    ["Terremoto", (t, a) => ({ p: [Math.sin(t * 61) * 0.12 * a, Math.abs(Math.sin(t * 47)) * 0.06 * a, Math.sin(t * 53) * 0.12 * a], r: [0, 0, Math.sin(t * 37) * 0.05 * a] })],
    ["Mareo", (t, a) => ({ r: [Math.sin(t * 1.3) * 0.15 * a, 0, Math.cos(t * 1.1) * 0.15 * a] })],
    ["Saludar", (t, a, w) => ({ r: [0, 0, w(t * 1.5) * 0.15 * a] })],
    ["Asentir", (t, a, w) => ({ r: [Math.max(0, w(t * 1.2)) * 0.25 * a, 0, 0] })],
    ["Negar", (t, a, w) => ({ r: [0, w(t * 1.5) * 0.35 * a, 0] })],
    ["Tambalear", (t, a, w) => ({ r: [0, 0, w(t * 0.8) * 0.12 * a], p: [w(t * 0.8) * 0.05 * a, 0, 0] })],
    ["Elástico", (t, a) => { const f = t % 1.5, k = 1 + (f < 1 ? (1 - anim.ease.outElastic(f)) * 0.3 * a : 0); return { s: [k, 2 - k, k] }; }],
    ["Pulso de color", (t, a, w) => { const k = 1 + Math.max(0, w(t * 0.7)) * 0.5 * a; return { tinte: [k, k, k] }; }],
    ["Arcoíris", (t) => { const h = t * 0.3; return { tinte: [0.6 + 0.6 * Math.sin(TAU * h), 0.6 + 0.6 * Math.sin(TAU * (h + 0.33)), 0.6 + 0.6 * Math.sin(TAU * (h + 0.66))] }; }],
    ["Destello", (t, a) => { const f = (t * 0.5) % 1, k = 1 + Math.max(0, 1 - f * 6) * 2 * Math.min(1, a); return { tinte: [k, k, k] }; }],
    ["Rodar", (t, a) => ({ r: [0, 0, -t * TAU * 0.5 * a], p: [ONDA[1](t * 0.25) * 2 * a, 0, 0] })],
    ["Voltereta", (t, a) => { const f = t % 2; return { r: [f < 1 ? anim.ease.inOutCubic(f) * TAU : 0, 0, 0], p: [0, f < 1 ? Math.sin(Math.PI * f) * 0.6 * a : 0, 0] }; }],
    ["Vuelta", (t) => { const f = t % 2.5; return { r: [0, f < 1 ? anim.ease.inOutCubic(f) * TAU : 0, 0] }; }],
    ["Deriva", (t, a) => ({ p: [Math.sin(t * 0.7) * 0.3 * a, Math.sin(t * 1.1) * 0.2 * a, Math.sin(t * 0.9) * 0.3 * a], r: [Math.sin(t * 0.5) * 0.1, Math.sin(t * 0.3) * 0.3, 0] })],
    ["Latido doble", (t, a) => { const f = t % 1.2, k = 1 + (Math.exp(-((f - 0.1) ** 2) * 300) + Math.exp(-((f - 0.35) ** 2) * 300)) * 0.12 * a; return { s: [k, k, k] }; }],
  ];
  const animCat = catalogo([{ v: MOV.map((m) => m[0]) }, { v: VELOCIDADES, def: 3 }, { v: INTENSIDADES, def: 2 }, { v: CURVAS }]);
  const activas = new Set();

  function adaptador(o) {
    if (o instanceof Grupo)
      return { pos: () => [o.x, o.y, o.z], setPos: (v) => { o.x = v[0]; o.y = v[1]; o.z = v[2]; }, rot: () => [o.rx, o.ry, o.rz],
               setRot: (v) => { o.rx = v[0]; o.ry = v[1]; o.rz = v[2]; }, esc: () => [o.sx, o.sy, o.sz], setEsc: (v) => { o.sx = v[0]; o.sy = v[1]; o.sz = v[2]; },
               fin: () => o.aplicar(), tinte: (c) => o.setColor(...c), visible: (v) => { o.visible = v; }, alpha: (v) => { o.alpha = v; }, vivo: () => o.partes.length > 0 };
    return { pos: () => o.position.toArray(), setPos: (v) => o.position.set(...v), rot: () => o.rotation.toArray(), setRot: (v) => o.rotation.set(...v),
             esc: () => o.scale.toArray(), setEsc: (v) => o.scale.set(...v), fin: () => {}, tinte: (c) => o.setColor(...c),
             visible: (v) => { o.visible = v; }, alpha: (v) => { o.alpha = v; }, vivo: () => o.alive };
  }

  // Anima una entidad o un objeto de la biblioteca. Devuelve { stop() }.
  function animar(objetivo, que) {
    const id = resolver(animCat, que, "Animación");
    const [m, v, i, c] = animCat.decode(id);
    const a = {
      ad: adaptador(objetivo), fn: MOV[m][1], vel: VEL[v], amp: INT[i], onda: ONDA[c], t: 0,
      dp: [0, 0, 0], dr: [0, 0, 0], ds: [1, 1, 1], nombre: animCat.nombre(id),
      stop() { activas.delete(a); },
    };
    activas.add(a);
    return a;
  }
  function pasoAnimaciones(dt) {
    for (const a of activas) {
      if (!a.ad.vivo()) { activas.delete(a); continue; }
      a.t += dt * a.vel;
      const r = a.fn(a.t, a.amp, a.onda) || {};
      if (r.p) { const p0 = a.ad.pos(); a.ad.setPos([p0[0] - a.dp[0] + r.p[0], p0[1] - a.dp[1] + r.p[1], p0[2] - a.dp[2] + r.p[2]]); a.dp = r.p; }
      if (r.r) { const r0 = a.ad.rot(); a.ad.setRot([r0[0] - a.dr[0] + r.r[0], r0[1] - a.dr[1] + r.r[1], r0[2] - a.dr[2] + r.r[2]]); a.dr = r.r; }
      if (r.s) { const s0 = a.ad.esc(); a.ad.setEsc([s0[0] / a.ds[0] * r.s[0], s0[1] / a.ds[1] * r.s[1], s0[2] / a.ds[2] * r.s[2]]); a.ds = r.s.map((x) => x || 1e-3); }
      if (r.tinte) a.ad.tinte(r.tinte);
      if (r.visible !== undefined) a.ad.visible(r.visible);
      if (r.alpha !== undefined) a.ad.alpha(r.alpha);
      a.ad.fin();
)NB",
R"NB(      if (r.una && a.t / 1 >= r.una) { if (r.visibleFinal === false) a.ad.visible(false); activas.delete(a); }
    }
    for (const g2 of grupos) if (g2.cuerpo && g2.cuerpo.alive) {
      const c = g2.centro;
      g2.x = g2.cuerpo.position.x - c[0] * g2.sx; g2.y = g2.cuerpo.position.y - c[1] * g2.sy; g2.z = g2.cuerpo.position.z - c[2] * g2.sz;
      g2.aplicar();
    }
  }

  // ===========================================================================
  // TEXTURAS (24 patrones x 16 paletas x 5 escalas x 4 variantes)
  // ===========================================================================
  const PALETAS = [
    ["Fuego", [0.9, 0.2, 0.05], [1, 0.8, 0.2]], ["Océano", [0.02, 0.2, 0.45], [0.3, 0.8, 0.95]], ["Bosque", [0.1, 0.3, 0.1], [0.5, 0.8, 0.3]],
    ["Tierra", [0.35, 0.22, 0.12], [0.75, 0.6, 0.4]], ["Nieve", [0.7, 0.8, 0.9], [1, 1, 1]], ["Lava", [0.15, 0.02, 0.02], [1, 0.45, 0.05]],
    ["Dulce", [1, 0.55, 0.75], [1, 0.95, 0.85]], ["Noche", [0.03, 0.03, 0.12], [0.4, 0.3, 0.9]], ["Oro", [0.5, 0.33, 0.05], [1, 0.88, 0.45]],
    ["Hielo", [0.4, 0.75, 0.95], [0.9, 1, 1]], ["Neón", [0.05, 0.02, 0.15], [0.1, 1, 0.9]], ["Arena", [0.75, 0.6, 0.35], [0.98, 0.9, 0.7]],
    ["Piedra", [0.3, 0.3, 0.32], [0.65, 0.65, 0.68]], ["Uva", [0.25, 0.05, 0.35], [0.8, 0.5, 0.95]], ["Menta", [0.1, 0.5, 0.45], [0.75, 1, 0.9]],
    ["Retro", [0.95, 0.4, 0.2], [0.2, 0.75, 0.75]],
  ];
  const ESC_TEX = ["Fina", "Normal", "Media", "Grande", "Gigante"];
  const VARIANTES = ["Uno", "Dos", "Tres", "Cuatro"];
  const hash = (x, y, s) => { let h = Math.imul(x * 374761393 + y * 668265263 + s * 2147483647, 1274126177); h ^= h >>> 13; h = Math.imul(h, 1103515245); return ((h ^ (h >>> 16)) >>> 0) / 4294967296; };
  const ruido = (x, y, s) => {
    const xi = Math.floor(x), yi = Math.floor(y), xf = x - xi, yf = y - yi, u = xf * xf * (3 - 2 * xf), v = yf * yf * (3 - 2 * yf);
    const a = hash(xi, yi, s), b = hash(xi + 1, yi, s), c = hash(xi, yi + 1, s), d = hash(xi + 1, yi + 1, s);
    return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v;
  };
  const fbm = (x, y, s) => { let v = 0, k = 0.5; for (let i = 0; i < 4; ++i) { v += ruido(x, y, s + i) * k; x *= 2; y *= 2; k *= 0.5; } return v / 0.9375; };
  const frac = (x) => x - Math.floor(x);
  // Cada patron devuelve 0..1 (mezcla entre los dos colores) para u, v en 0..1 (repetible).
  const PATRONES = [
    ["Degradado", (u, v) => v],
    ["Rayas", (u, v, k) => (frac(v * k) < 0.5 ? 0 : 1)],
    ["Rayas diagonales", (u, v, k) => (frac((u + v) * k) < 0.5 ? 0 : 1)],
    ["Cuadros", (u, v, k) => ((Math.floor(u * k) + Math.floor(v * k)) % 2)],
    ["Lunares", (u, v, k) => (Math.hypot(frac(u * k) - 0.5, frac(v * k) - 0.5) < 0.28 ? 1 : 0)],
    ["Ladrillos", (u, v, k) => { const y = v * k, x = u * k / 2 + (Math.floor(y) % 2) * 0.5; return frac(y) < 0.1 || frac(x) < 0.05 ? 1 : 0.15 * hash(Math.floor(x), Math.floor(y), 3); }],
    ["Baldosas", (u, v, k) => (frac(u * k) < 0.06 || frac(v * k) < 0.06 ? 1 : 0)],
    ["Madera", (u, v, k, s) => frac((u * 0.3 + fbm(u * 4, v * 4, s) * 0.6) * k * 2) ** 0.6],
    ["Mármol", (u, v, k, s) => 0.5 + 0.5 * Math.sin((u + fbm(u * 3, v * 3, s) * 2) * k * 3)],
    ["Nubes", (u, v, k, s) => fbm(u * k, v * k, s)],
    ["Piedra", (u, v, k, s) => (fbm(u * k * 1.5, v * k * 1.5, s) > 0.55 ? 1 : 0.3 * fbm(u * k * 6, v * k * 6, s + 9))],
    ["Hierba", (u, v, k, s) => hash(Math.floor(u * k * 8), Math.floor(v * k * 2 + u * 3), s) * 0.8 + 0.2 * v],
    ["Agua", (u, v, k, s) => 0.5 + 0.5 * Math.sin(v * k * 6 + fbm(u * 3, v * 3, s) * 4)],
    ["Lava", (u, v, k, s) => Math.pow(fbm(u * k, v * k, s), 3) * 2.5],
    ["Estrellas", (u, v, k, s) => (hash(Math.floor(u * k * 8), Math.floor(v * k * 8), s) > 0.93 ? 1 : 0)],
    ["Hexágonos", (u, v, k) => { const x = u * k * 1.15, y = v * k + (Math.floor(x) % 2) * 0.5; return Math.min(frac(x), frac(y), 1 - frac(y)) < 0.08 ? 1 : 0; }],
    ["Escamas", (u, v, k) => { const y = v * k, x = u * k + (Math.floor(y) % 2) * 0.5; return Math.hypot(frac(x) - 0.5, frac(y)) < 0.55 ? frac(y) : 1; }],
    ["Tela", (u, v, k) => 0.5 + 0.25 * Math.sin(u * k * 20) * Math.sin(v * k * 20)],
    ["Circuito", (u, v, k, s) => { const x = Math.floor(u * k * 4), y = Math.floor(v * k * 4); return hash(x, y, s) > 0.6 && (frac(u * k * 4) < 0.2 || frac(v * k * 4) < 0.2) ? 1 : 0; }],
    ["Ruido", (u, v, k, s) => hash(Math.floor(u * 64), Math.floor(v * 64), s)],
    ["Ondas", (u, v, k) => 0.5 + 0.5 * Math.sin(Math.hypot(u - 0.5, v - 0.5) * k * 12)],
    ["Rombos", (u, v, k) => (Math.abs(frac(u * k) - 0.5) + Math.abs(frac(v * k) - 0.5) < 0.35 ? 1 : 0)],
    ["Corazones", (u, v, k) => { const x = (frac(u * k) - 0.5) * 2.4, y = -(frac(v * k) - 0.55) * 2.4; return Math.pow(x * x + y * y - 1, 3) - x * x * y * y * y < 0 ? 1 : 0; }],
    ["Camuflaje", (u, v, k, s) => Math.floor(fbm(u * k, v * k, s) * 4) / 3],
  ];
  const texCat = catalogo([{ v: PATRONES.map((q) => q[0]) }, { v: PALETAS.map((q) => q[0]) }, { v: ESC_TEX, def: 1 }, { v: VARIANTES }]);
  const texturasHechas = new Set();
  // Crea la imagen (64x64) y devuelve su nombre para setImage / ui.image.
  function textura(que) {
    const id = resolver(texCat, que, "Textura");
    const nombre = "tex:" + id;
    if (texturasHechas.has(nombre)) return nombre;
    texturasHechas.add(nombre);
    const [pi, pa, es, va] = texCat.decode(id);
    const k = [8, 4, 2, 1, 0.5][es] * (pi === 0 ? 0 : 1) || 1;
    const c1 = PALETAS[pa][1], c2 = PALETAS[pa][2], fn = PATRONES[pi][1];
    const contraste = [1, 0.8, 1.2, 0.6][va];
    images.generate(nombre, 64, 64, (x, y) => {
      const t = Math.max(0, Math.min(1, 0.5 + (fn(x / 64, y / 64, k, va * 17 + pi) - 0.5) * contraste));
      return [c1[0] + (c2[0] - c1[0]) * t, c1[1] + (c2[1] - c1[1]) * t, c1[2] + (c2[2] - c1[2]) * t, 1];
    });
    return nombre;
  }

  // ===========================================================================
  // FISICAS (24 tipos x 8 masas x 6 rebotes x 6 gravedades x 4 fricciones)
  // ===========================================================================
  const TIPOS_FIS = [
    ["Pelota de goma", 1, 0.8, 0.6, "sphere"], ["Pelota de tenis", 0.6, 0.7, 0.5, "sphere"], ["Bola de bolos", 7, 0.1, 0.3, "sphere"],
    ["Globo", 0.1, 0.5, 0.2, "sphere", 0.1], ["Pluma", 0.05, 0, 0.9, "box", 0.08], ["Caja de madera", 3, 0.1, 0.7, "box"],
    ["Caja de metal", 12, 0.05, 0.4, "box"], ["Bloque de hielo", 4, 0.1, 0.02, "box"], ["Piedra", 8, 0.05, 0.9, "sphere"],
    ["Gelatina", 1.5, 0.5, 0.8, "box"], ["Saltarín", 1, 0.95, 0.4, "sphere"], ["Nube", 0.2, 0.2, 0.5, "box", -0.05],
    ["Moneda", 0.3, 0.3, 0.5, "box"], ["Barril", 6, 0.15, 0.6, "box"], ["Neumático", 4, 0.6, 0.9, "sphere"],
    ["Cohete", 2, 0.1, 0.3, "box", -0.6], ["Hoja", 0.05, 0, 0.8, "box", 0.15], ["Burbuja", 0.02, 0.9, 0.1, "sphere", -0.1],
    ["Bala de cañón", 20, 0.05, 0.3, "sphere"], ["Corcho", 0.2, 0.4, 0.6, "box"], ["Esponja", 0.3, 0.3, 0.95, "box"],
    ["Dado", 0.5, 0.35, 0.6, "box"], ["Canica", 0.2, 0.6, 0.1, "sphere"], ["Personaje", 1, 0, 0, "sphere"],
  ];
  const MASAS = ["Ligerísimo", "Muy ligero", "Ligero", "Normal", "Pesado", "Muy pesado", "Macizo", "Colosal"];
  const MASA_K = [0.1, 0.25, 0.5, 1, 2, 4, 8, 20];
  const REBOTES = ["Sin rebote", "Poco rebote", "Rebote normal", "Mucho rebote", "Superrebote", "Rebote original"];
  const REB_K = [0, 0.2, 0.5, 0.75, 0.95, -1];
  const GRAVEDADES = ["Tierra", "Luna", "Marte", "Júpiter", "Sin gravedad", "Al revés"];
  const GRAV_K = [1, 0.17, 0.38, 2.5, 0, -0.5];
  const FRICCIONES = ["Normal", "Resbaloso", "Agarre", "Sin fricción"];
  const FRIC_K = [1, 0.2, 2, 0];
  const fisCat = catalogo([{ v: TIPOS_FIS.map((q) => q[0]) }, { v: MASAS, def: 3 }, { v: REBOTES, def: 5 }, { v: GRAVEDADES }, { v: FRICCIONES }]);
  function opcionesFisica(que) {
    const [t, m, r, g2, f] = fisCat.decode(resolver(fisCat, que, "Física"));
    const T = TIPOS_FIS[t];
    return { mass: T[1] * MASA_K[m], bounce: REB_K[r] < 0 ? T[2] : REB_K[r], friction: Math.min(1, T[3] * FRIC_K[f]),
             gravityScale: (T[5] === undefined ? 1 : T[5]) * GRAV_K[g2], shape: T[4] };
  }
  function aplicarFisica(obj, que) { return obj.addBody(opcionesFisica(que)); }

  // ===========================================================================
  // EFECTOS de particulas (30 tipos x 12 colores x 5 tamanos x 4 cantidades)
  // ===========================================================================
  const COLORES = [["Fuego", [1, 0.55, 0.1], [1, 0.1, 0]], ["Oro", [1, 0.85, 0.3], [1, 0.5, 0.1]], ["Hielo", [0.7, 0.95, 1], [0.3, 0.6, 1]],
                   ["Veneno", [0.5, 1, 0.3], [0.1, 0.5, 0.1]], ["Magia", [0.8, 0.4, 1], [0.3, 0.3, 1]], ["Amor", [1, 0.4, 0.6], [1, 0.8, 0.9]],
                   ["Agua", [0.3, 0.6, 1], [0.8, 0.95, 1]], ["Humo", [0.6, 0.6, 0.6], [0.3, 0.3, 0.3]], ["Arcoíris", [1, 0.3, 0.3], [0.3, 0.6, 1]],
                   ["Noche", [0.3, 0.3, 0.8], [0.05, 0.05, 0.2]], ["Neón", [0.1, 1, 0.9], [1, 0.1, 0.8]], ["Blanco", [1, 1, 1], [0.8, 0.85, 0.9]]];
  const TAM_EF = ["Mini", "Pequeño", "Normal", "Grande", "Enorme"];
  const TAM_K = [0.4, 0.7, 1, 1.6, 2.5];
  const CANTIDADES = ["Pocas", "Normal", "Muchas", "Lluvia de"];
  const CANT_K = [0.4, 1, 2, 4];
  // [nombre, opciones base, continuo]
  const EFECTOS = [
    ["Explosión", { count: 50, speed: 6, size: 0.4, sizeEnd: 0, life: 0.8, gravity: [0, -4, 0] }],
    ["Fuegos artificiales", { count: 80, speed: 7, size: 0.18, life: 1.4, gravity: [0, -3, 0], shape: "star" }],
    ["Chispas", { count: 30, speed: 8, size: 0.08, life: 0.5, gravity: [0, -10, 0], shape: "square" }],
    ["Humo", { rate: 15, speed: 0.8, direction: [0, 1, 0], spread: 0.3, size: 0.5, sizeEnd: 1.6, life: 2.5, additive: false, alpha: 0.5 }, true],
    ["Fuego", { rate: 40, speed: 1.6, direction: [0, 1, 0], spread: 0.25, size: 0.5, sizeEnd: 0.05, life: 0.9 }, true],
    ["Burbujas", { count: 25, speed: 1.2, direction: [0, 1, 0], spread: 0.5, size: 0.3, life: 1.8, shape: "ring", additive: false }],
    ["Corazones", { count: 12, speed: 2, direction: [0, 1, 0], spread: 0.4, size: 0.45, life: 1.3, shape: "heart", additive: false, gravity: [0, 1, 0] }],
    ["Estrellas", { count: 30, speed: 4, size: 0.35, life: 0.9, shape: "star" }],
    ["Confeti", { count: 60, speed: 6, size: 0.15, life: 1.6, gravity: [0, -8, 0], shape: "square", spin: 8, additive: false }],
    ["Lluvia", { rate: 120, speed: 10, direction: [0, -1, 0], spread: 0.02, size: 0.05, life: 1, area: [10, 0, 10], additive: false }, true],
    ["Nieve", { rate: 60, speed: 0.8, direction: [0, -1, 0], spread: 0.3, size: 0.12, life: 6, area: [12, 0, 12], shape: "circle", additive: false }, true],
    ["Polvo", { count: 15, speed: 1.5, direction: [0, 0.3, 0], size: 0.4, sizeEnd: 0.8, life: 0.6, additive: false, alpha: 0.6 }],
    ["Destellos mágicos", { rate: 30, speed: 0.8, size: 0.15, life: 1, shape: "star", area: [1, 1, 1] }, true],
    ["Rayo", { count: 40, speed: 12, direction: [0, -1, 0], spread: 0.05, size: 0.12, life: 0.25, shape: "square" }],
    ["Hojas", { rate: 8, speed: 0.6, direction: [0, -1, 0], spread: 0.6, size: 0.25, life: 5, area: [8, 0, 8], spin: 2, shape: "square", additive: false }, true],
    ["Pétalos", { rate: 10, speed: 0.5, direction: [0, -1, 0], spread: 0.7, size: 0.2, life: 5, area: [8, 0, 8], spin: 3, shape: "heart", additive: false }, true],
    ["Brillo", { count: 10, speed: 0.5, size: 0.6, sizeEnd: 0, life: 0.6, shape: "star" }],
    ["Monedas", { count: 20, speed: 5, direction: [0, 1, 0], spread: 0.5, size: 0.3, life: 1.2, gravity: [0, -9, 0], shape: "circle" }],
    ["Vapor", { rate: 12, speed: 1, direction: [0, 1, 0], spread: 0.15, size: 0.3, sizeEnd: 1, life: 1.5, additive: false, alpha: 0.4 }, true],
    ["Salpicadura", { count: 30, speed: 4, direction: [0, 1, 0], spread: 0.6, size: 0.15, life: 0.7, gravity: [0, -12, 0], shape: "circle" }],
    ["Portal", { rate: 60, speed: 0.4, size: 0.2, life: 1.2, shape: "ring", area: [1.5, 1.5, 0] }, true],
)NB",
R"NB(    ["Aura", { rate: 25, speed: 0.6, direction: [0, 1, 0], spread: 0.1, size: 0.35, sizeEnd: 0, life: 1, area: [1, 0, 1] }, true],
    ["Estela", { rate: 50, speed: 0.2, size: 0.25, sizeEnd: 0, life: 0.4 }, true],
    ["Cometa", { count: 40, speed: 9, direction: [1, -0.4, 0], spread: 0.1, size: 0.3, sizeEnd: 0, life: 0.7 }],
    ["Sueño", { rate: 3, speed: 0.6, direction: [0.3, 1, 0], spread: 0.1, size: 0.35, life: 2, shape: "ring", additive: false }, true],
    ["Curación", { count: 25, speed: 1.5, direction: [0, 1, 0], spread: 0.3, size: 0.25, life: 1.2, shape: "star", area: [1, 0, 1] }],
    ["Lava", { count: 25, speed: 5, direction: [0, 1, 0], spread: 0.4, size: 0.3, life: 1.3, gravity: [0, -9, 0] }],
    ["Veneno", { rate: 20, speed: 0.7, direction: [0, 1, 0], spread: 0.4, size: 0.3, life: 1.4, shape: "ring", additive: false }, true],
    ["Cristales", { count: 25, speed: 5, size: 0.25, life: 1, gravity: [0, -8, 0], shape: "square", spin: 6 }],
    ["Electricidad", { rate: 50, speed: 5, size: 0.08, life: 0.15, shape: "square", area: [0.6, 0.6, 0.6] }, true],
  ];
  const efCat = catalogo([{ v: EFECTOS.map((e) => e[0]) }, { v: COLORES.map((c) => c[0]) }, { v: TAM_EF, def: 2 }, { v: CANTIDADES, def: 1 }]);
  // Lanza un efecto. Los continuos (fuego, lluvia...) devuelven un emisor con stop()/remove().
  function efecto(que, posicion, opts) {
    const [e, c, t, n] = efCat.decode(resolver(efCat, que, "Efecto"));
    const base = EFECTOS[e][1], col = COLORES[c];
    const o = Object.assign({}, base, opts || {});
    o.color = col[1]; o.colorEnd = col[2];
    o.size = (base.size || 0.2) * TAM_K[t];
    if (base.sizeEnd !== undefined) o.sizeEnd = base.sizeEnd * TAM_K[t];
    o.speed = (base.speed || 1) * Math.sqrt(TAM_K[t]);
    if (posicion && posicion.toArray) posicion = posicion.toArray();
    if (posicion instanceof Grupo) posicion = [posicion.x, posicion.y, posicion.z];
    if (Array.isArray(posicion)) o.position = posicion;
    else if (posicion && posicion.id !== undefined) o.follow = posicion;
    if (EFECTOS[e][2]) { o.rate = (base.rate || 20) * CANT_K[n]; return particles.emitter(o); }
    o.count = Math.round((base.count || 30) * CANT_K[n]);
    particles.burst(o);
    return null;
  }

  // ===========================================================================
  const cats = { objetos: objetosCat, animaciones: animCat, texturas: texCat, fisicas: fisCat, efectos: efCat };
  Object.assign(B, {
    objetos: objetosCat, animaciones: animCat, texturas: texCat, fisicas: fisCat, efectos: efCat,
    get total() { return objetosCat.total + animCat.total + texCat.total + fisCat.total + efCat.total; },
    crear: crearObjeto, create: crearObjeto,
    animar, animate: animar,
    textura, texture: textura,
    fisica: opcionesFisica, aplicarFisica,
    efecto, effect: efecto,
    Grupo,
    // Busca en toda la biblioteca: [{ tipo, id, nombre }]
    buscar(q, limite) {
      const r = [];
      for (const k in cats) for (const id of cats[k].lista(q, limite || 20)) r.push({ tipo: k, id, nombre: cats[k].nombre(id) });
      return r.slice(0, limite || 100);
    },
    _paso: pasoAnimaciones,
  });
  g.biblioteca = B;
  g.library = B;
})(globalThis);
)NB",
nullptr};
