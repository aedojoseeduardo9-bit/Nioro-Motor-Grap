#!/usr/bin/env python3
"""Genera el cargador de OpenGL del motor para PC (Windows, Mac, Linux).

Lee las funciones y constantes que usa el motor (buscandolas en engine/src) y sus
definiciones en la cabecera oficial de Khronos (GLES3/gl3.h, son iguales en OpenGL 3.3).
Escribe engine/include/nioro/render/GLDesktop.h y engine/src/render/GLLoader.cpp.
Uso: python3 tools/gen_gl.py [/usr/include/GLES3/gl3.h]
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
header = Path(sys.argv[1] if len(sys.argv) > 1 else "/usr/include/GLES3/gl3.h").read_text()

src = ""
for p in (ROOT / "engine" / "src").rglob("*"):
    if p.suffix in (".cpp", ".h", ".inc") and "GLLoader" not in p.name:
        src += p.read_text()
funcs = sorted(set(re.findall(r"\bgl[A-Z][A-Za-z0-9]*\b", src)))
consts = sorted(set(re.findall(r"\bGL_[A-Z0-9_]+\b", src)))

protos = {}
for m in re.finditer(r"GL_APICALL\s+(.+?)\s*GL_APIENTRY\s+(gl\w+)\s*\(([^)]*)\);", header):
    protos[m.group(2)] = (m.group(1).strip(), m.group(3).strip())
values = dict(re.findall(r"#define\s+(GL_[A-Z0-9_]+)\s+(0x[0-9A-Fa-f]+|\d+)", header))

missing = [f for f in funcs if f not in protos] + [c for c in consts if c not in values]
if missing:
    sys.exit("No encontrado en la cabecera: " + ", ".join(missing))

h = ["// GENERADO por tools/gen_gl.py - no editar a mano.",
     "// OpenGL para PC: punteros a funciones cargados al arrancar (Windows, Mac, Linux).",
     "#pragma once", "", "#include <cstddef>", "#include <cstdint>", "",
     "#if defined(_WIN32)", "#define NIORO_GLAPI __stdcall", "#else", "#define NIORO_GLAPI", "#endif", "",
     "typedef unsigned int GLenum;", "typedef unsigned char GLboolean;", "typedef unsigned int GLbitfield;",
     "typedef void GLvoid;", "typedef int GLint;", "typedef int GLsizei;", "typedef unsigned int GLuint;",
     "typedef float GLfloat;", "typedef char GLchar;", "typedef unsigned char GLubyte;",
     "typedef std::ptrdiff_t GLsizeiptr;", "typedef std::ptrdiff_t GLintptr;", ""]
for c in consts:
    h.append(f"#define {c} {values[c]}")
h += ["", "namespace nioro {", "// Carga todas las funciones con la funcion de la plataforma (p. ej. glfwGetProcAddress).",
      "// Devuelve false si falta alguna.", "bool loadGL(void* (*getProc)(const char* name));", "}  // namespace nioro", "",
      'extern "C" {']
for f in funcs:
    ret, args = protos[f]
    h.append(f"typedef {ret} (NIORO_GLAPI *PFN_{f})({args});")
    h.append(f"extern PFN_{f} nioro_{f};")
h.append("}")
for f in funcs:
    h.append(f"#define {f} nioro_{f}")
(ROOT / "engine/include/nioro/render/GLDesktop.h").write_text("\n".join(h) + "\n")

c = ["// GENERADO por tools/gen_gl.py - no editar a mano.", "#include \"nioro/render/GL.h\"", "",
     "#if !defined(__ANDROID__)", "", "#include \"nioro/core/Log.h\"", "", 'extern "C" {']
for f in funcs:
    c.append(f"PFN_{f} nioro_{f} = nullptr;")
c += ["}", "", "namespace nioro {", "", "bool loadGL(void* (*getProc)(const char* name)) {", "    bool ok = true;"]
for f in funcs:
    c.append(f'    nioro_{f} = reinterpret_cast<PFN_{f}>(getProc("{f}"));')
    c.append(f'    if (!nioro_{f}) {{ NIORO_ERROR("OpenGL: falta {f}"); ok = false; }}')
c += ["    return ok;", "}", "", "}  // namespace nioro", "", "#endif"]
(ROOT / "engine/src/render/GLLoader.cpp").write_text("\n".join(c) + "\n")
print(f"{len(funcs)} funciones, {len(consts)} constantes")
