#!/usr/bin/env python3
"""nioro - herramienta de linea de comandos de Nioro Motor Grap.

Es el "boton" de compilar: el futuro editor llamara a estos mismos comandos.

  python3 tools/nioro.py build                     compila el motor (PC)
  python3 tools/nioro.py run examples/hola-cubo    ejecuta un juego en PC
  python3 tools/nioro.py new mi-juego              crea un juego nuevo en games/
  python3 tools/nioro.py apk examples/juego-esquiva --name "Esquiva"
                                                   compila un APK para Android
  python3 tools/nioro.py materials search madera   explora los 64.000 materiales
  python3 tools/nioro.py doctor                    revisa que todo este instalado
"""

from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD_DIR = ROOT / "build"
ANDROID_DIR = ROOT / "runtime" / "android"
EXE = ".exe" if os.name == "nt" else ""


def info(msg: str) -> None:
    print(f"[nioro] {msg}", flush=True)


def fail(msg: str, code: int = 1) -> None:
    print(f"[nioro] ERROR: {msg}", file=sys.stderr, flush=True)
    sys.exit(code)


def run(cmd: list[str], cwd: Path | None = None) -> int:
    info(" ".join(str(c) for c in cmd))
    return subprocess.call([str(c) for c in cmd], cwd=str(cwd) if cwd else None)


# ---------------------------------------------------------------------------
# PC
# ---------------------------------------------------------------------------
def binary(name: str) -> Path:
    for sub in ("runtime/desktop", "tools/materials", "tests"):
        for cfg in ("", "Release", "Debug"):
            p = BUILD_DIR / sub / cfg / (name + EXE)
            if p.exists():
                return p
    return BUILD_DIR / name


def cmd_build(args: argparse.Namespace) -> int:
    if not (BUILD_DIR / "CMakeCache.txt").exists():
        gen = ["-G", "Ninja"] if shutil.which("ninja") else []
        if run(["cmake", "-S", ROOT, "-B", BUILD_DIR, "-DCMAKE_BUILD_TYPE=Release", *gen]) != 0:
            return 1
    return run(["cmake", "--build", BUILD_DIR, "--config", "Release", "--parallel"])


def ensure_built() -> None:
    if cmd_build(argparse.Namespace()) != 0:
        fail("la compilacion fallo")


def cmd_run(args: argparse.Namespace) -> int:
    game = Path(args.game).resolve()
    if not (game / "main.js").exists():
        fail(f"no existe {game / 'main.js'}")
    ensure_built()
    extra = []
    if args.frames is not None:
        extra += ["--frames", str(args.frames)]
    if args.screenshot:
        extra += ["--screenshot", args.screenshot]
    return run([binary("nioro-player"), game, *extra])


def cmd_materials(args: argparse.Namespace) -> int:
    ensure_built()
    return run([binary("nioro-materials"), *args.rest])


# ---------------------------------------------------------------------------
# Juegos nuevos
# ---------------------------------------------------------------------------
TEMPLATE = """// {name} - creado con Nioro Motor Grap
scene.camera.set([0, 3, 7], [0, 0.5, 0], 55);
scene.light.set([-0.5, -1, -0.4], [1, 0.96, 0.9], 3);

scene.create("plane", {{ scale: [30, 1, 30], material: "Suelo/Arena" }});
const jugador = scene.create("sphere", {{ position: [0, 0.5, 0], material: "Plástico/Rojo/Pulido" }});

nioro.onUpdate((dt) => {{
  const p = input.pointer;
  if (input.key("ArrowLeft") || (p.down && p.x < nioro.width / 2)) jugador.position.x -= 4 * dt;
  if (input.key("ArrowRight") || (p.down && p.x >= nioro.width / 2)) jugador.position.x += 4 * dt;
  jugador.rotation.y += dt;
}});
"""


def cmd_new(args: argparse.Namespace) -> int:
    slug = re.sub(r"[^a-zA-Z0-9_-]+", "-", args.name).strip("-").lower() or "juego"
    dest = Path(args.dir).resolve() / slug
    if dest.exists():
        fail(f"ya existe {dest}")
    dest.mkdir(parents=True)
    (dest / "main.js").write_text(TEMPLATE.format(name=args.name), encoding="utf-8")
    info(f"Juego creado en {dest}")
    info(f"Pruebalo con: python3 tools/nioro.py run {dest.relative_to(Path.cwd()) if dest.is_relative_to(Path.cwd()) else dest}")
    return 0


# ---------------------------------------------------------------------------
# Android
# ---------------------------------------------------------------------------
def android_sdk() -> Path | None:
    for var in ("ANDROID_HOME", "ANDROID_SDK_ROOT"):
        v = os.environ.get(var)
        if v and Path(v).exists():
            return Path(v)
    for guess in (Path.home() / "Android" / "Sdk", Path.home() / "Library" / "Android" / "sdk",
                  Path(os.environ.get("LOCALAPPDATA", "")) / "Android" / "Sdk"):
        if guess.exists():
            return guess
    return None


def cmd_apk(args: argparse.Namespace) -> int:
    game = Path(args.game).resolve()
    if not (game / "main.js").exists():
        fail(f"no existe {game / 'main.js'}")
    sdk = android_sdk()
    if not sdk:
        fail("no se encontro el Android SDK. Instala Android Studio (o las command-line tools) "
             "y define ANDROID_HOME. Ver docs/android.md")
    (ANDROID_DIR / "local.properties").write_text(f"sdk.dir={sdk.as_posix()}\n", encoding="utf-8")

    name = args.name or game.name.replace("-", " ").title()
    slug = re.sub(r"[^a-z0-9]", "", name.lower()) or "juego"
    app_id = args.id or f"com.nioro.{slug}"
    variant = "Release" if args.release else "Debug"

    gradlew = ANDROID_DIR / ("gradlew.bat" if os.name == "nt" else "gradlew")
    gradle = [str(gradlew)] if gradlew.exists() else [shutil.which("gradle") or "gradle"]
    props = [f"-PnioroGame={game}", f"-PnioroAppName={name}", f"-PnioroAppId={app_id}",
             f"-PnioroVersion={args.version}"]
    if args.keystore:
        props += [f"-PnioroKeystore={Path(args.keystore).resolve()}",
                  f"-PnioroKeystorePassword={os.environ.get('NIORO_KEYSTORE_PASSWORD', '')}",
                  f"-PnioroKeyAlias={args.key_alias}",
                  f"-PnioroKeyPassword={os.environ.get('NIORO_KEY_PASSWORD', os.environ.get('NIORO_KEYSTORE_PASSWORD', ''))}"]

    info(f"Compilando APK de '{name}' ({app_id}) ...")
    if run([*gradle, f"assemble{variant}", *props], cwd=ANDROID_DIR) != 0:
        fail("la compilacion de Android fallo")

    out_dir = ANDROID_DIR / "app" / "build" / "outputs" / "apk" / variant.lower()
    apks = sorted(out_dir.glob("*.apk"))
    if not apks:
        fail(f"no se encontro el APK en {out_dir}")
    dest_dir = Path(args.out).resolve()
    dest_dir.mkdir(parents=True, exist_ok=True)
    dest = dest_dir / f"{slug}-{variant.lower()}.apk"
    shutil.copy2(apks[0], dest)
    info(f"APK listo: {dest}")
    info("Instalalo con: adb install -r " + str(dest))
    return 0


# ---------------------------------------------------------------------------
def cmd_doctor(args: argparse.Namespace) -> int:
    checks = [
        ("cmake", shutil.which("cmake")),
        ("compilador C++", shutil.which("c++") or shutil.which("g++") or shutil.which("clang++") or shutil.which("cl")),
        ("ninja (opcional)", shutil.which("ninja")),
        ("java (para Android)", shutil.which("java")),
        ("Android SDK", str(android_sdk()) if android_sdk() else None),
        ("adb (opcional)", shutil.which("adb")),
    ]
    ok = True
    for name, found in checks:
        print(f"  {'OK ' if found else '-- '} {name}: {found or 'no encontrado'}")
        ok = ok and (found is not None or "opcional" in name)
    return 0 if ok else 1


def main() -> int:
    p = argparse.ArgumentParser(prog="nioro", description="Nioro Motor Grap")
    sub = p.add_subparsers(dest="cmd", required=True)

    sub.add_parser("build", help="compila el motor para PC").set_defaults(fn=cmd_build)

    r = sub.add_parser("run", help="ejecuta un juego en PC")
    r.add_argument("game")
    r.add_argument("--frames", type=int)
    r.add_argument("--screenshot")
    r.set_defaults(fn=cmd_run)

    n = sub.add_parser("new", help="crea un juego nuevo")
    n.add_argument("name")
    n.add_argument("--dir", default=str(ROOT / "games"))
    n.set_defaults(fn=cmd_new)

    a = sub.add_parser("apk", help="compila un APK de Android")
    a.add_argument("game")
    a.add_argument("--name", help="nombre visible de la app")
    a.add_argument("--id", help="id del paquete, p.ej. com.miempresa.juego")
    a.add_argument("--version", default="1.0")
    a.add_argument("--release", action="store_true", help="version de publicacion")
    a.add_argument("--keystore", help="keystore de firma (contrasena en NIORO_KEYSTORE_PASSWORD)")
    a.add_argument("--key-alias", default="nioro")
    a.add_argument("--out", default=str(ROOT / "dist"))
    a.set_defaults(fn=cmd_apk)

    m = sub.add_parser("materials", help="explora la biblioteca de materiales")
    m.add_argument("rest", nargs=argparse.REMAINDER)
    m.set_defaults(fn=cmd_materials)

    sub.add_parser("doctor", help="revisa las herramientas instaladas").set_defaults(fn=cmd_doctor)

    args = p.parse_args()
    return args.fn(args)


if __name__ == "__main__":
    sys.exit(main())
