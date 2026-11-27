#!/usr/bin/env python3
"""Incrusta engine/src/script/Biblioteca.js en C++ (Biblioteca.inc), en trozos de menos
de 12 KB (Visual Studio no acepta textos literales mas largos).
Uso: python3 tools/gen_js_inc.py"""
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
src = (ROOT / "engine/src/script/Biblioteca.js").read_text(encoding="utf-8")
partes, actual = [], ""
for linea in src.splitlines(keepends=True):
    if len((actual + linea).encode("utf-8")) > 12000:
        partes.append(actual)
        actual = ""
    actual += linea
partes.append(actual)
assert all(')NB"' not in p for p in partes)
out = ["// GENERADO por tools/gen_js_inc.py desde Biblioteca.js - no editar a mano.",
       "static const char* const kBibliotecaPartes[] = {"]
for p in partes:
    out.append('R"NB(' + p + ')NB",')
out.append("nullptr};")
(ROOT / "engine/src/script/Biblioteca.inc").write_text("\n".join(out) + "\n", encoding="utf-8")
print(len(partes), "trozos,", len(src.encode("utf-8")), "bytes")
