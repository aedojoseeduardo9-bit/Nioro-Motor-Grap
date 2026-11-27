#!/usr/bin/env python3
"""nioro - herramienta de linea de comandos de Nioro Motor Grap.

Es el "boton" de compilar: el futuro editor llamara a estos mismos comandos.

  python3 tools/nioro.py build                     compila el motor (PC)
  python3 tools/nioro.py run examples/hola-cubo    ejecuta un juego en PC
  python3 tools/nioro.py new mi-juego              crea un juego nuevo en games/
  python3 tools/nioro.py apk examples/juego-esquiva --name "Esquiva"
                                                   compila un APK para Android
  python3 tools/nioro.py export examples/menu      instalable para este sistema:
                                                   Windows (.zip), Mac (.dmg) o Linux (.tar.gz)
  python3 tools/nioro.py materials search madera   explora los 64.000 materiales
  python3 tools/nioro.py doctor                    revisa que todo este instalado
"""

from __future__ import annotations

import argparse
import json
import os
import platform
import tarfile
import tempfile
import zipfile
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
# Preparar un juego para empaquetar
# ---------------------------------------------------------------------------
def game_meta(game: Path) -> dict:
    f = game / "nioro.json"
    if f.exists():
        try:
            return json.loads(f.read_text(encoding="utf-8"))
        except json.JSONDecodeError as e:
            fail(f"{f} no es JSON valido: {e}")
    return {}


def stage_game(game: Path, dest: Path) -> dict:
    """Copia el juego a dest. Si nioro.json tiene "include", copia esos juegos en dest/juegos/."""
    if not (game / "main.js").exists():
        fail(f"no existe {game / 'main.js'}")
    meta = game_meta(game)
    if dest.exists():
        shutil.rmtree(dest)
    shutil.copytree(game, dest, ignore=shutil.ignore_patterns(".*", "__pycache__", "build"))
    for dest_name, rel in (meta.get("files") or {}).items():
        src = (game / rel).resolve()
        if not src.exists():
            info(f"aviso: files '{dest_name}': no existe {src} (se omite)")
            continue
        (dest / dest_name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(src, dest / dest_name)
    for key, rel in (meta.get("include") or {}).items():
        src = (game / rel).resolve()
        if not (src / "main.js").exists():
            fail(f"include '{key}': no existe {src / 'main.js'}")
        shutil.copytree(src, dest / "juegos" / key, ignore=shutil.ignore_patterns(".*", "__pycache__"))
    return meta


def slugify(name: str) -> str:
    return re.sub(r"[^a-z0-9]+", "-", name.lower()).strip("-") or "juego"


def current_platform() -> str:
    s = platform.system()
    return {"Windows": "windows", "Darwin": "mac"}.get(s, "linux")


# ---------------------------------------------------------------------------
# Exportar para PC (Windows, Mac, Linux)
# ---------------------------------------------------------------------------
INFO_PLIST = """<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>CFBundleName</key><string>{name}</string>
  <key>CFBundleDisplayName</key><string>{name}</string>
  <key>CFBundleExecutable</key><string>{exe}</string>
  <key>CFBundleIdentifier</key><string>{app_id}</string>
  <key>CFBundleVersion</key><string>{version}</string>
  <key>CFBundleShortVersionString</key><string>{version}</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>LSMinimumSystemVersion</key><string>11.0</string>
  <key>NSHighResolutionCapable</key><true/>
  <key>LSApplicationCategoryType</key><string>public.app-category.games</string>
</dict>
</plist>
"""


def build_release() -> Path:
    bdir = ROOT / "build-export"
    if not (bdir / "CMakeCache.txt").exists():
        gen = ["-G", "Ninja"] if shutil.which("ninja") and os.name != "nt" else []
        extra = os.environ.get("NIORO_CMAKE_ARGS", "").split()
        if run(["cmake", "-S", ROOT, "-B", bdir, "-DCMAKE_BUILD_TYPE=Release", "-DNIORO_BUILD_TESTS=OFF",
                "-DNIORO_BUILD_TOOLS=OFF", *gen, *extra]) != 0:
            fail("no se pudo configurar la compilacion")
    if run(["cmake", "--build", bdir, "--config", "Release", "--parallel", "--target", "nioro-player"]) != 0:
        fail("la compilacion fallo")
    for cfg in ("", "Release"):
        p = bdir / "runtime" / "desktop" / cfg / ("nioro-player" + EXE)
        if p.exists():
            return p
    fail("no se encontro nioro-player despues de compilar")
    return Path()


def cmd_export(args: argparse.Namespace) -> int:
    game = Path(args.game).resolve()
    meta = game_meta(game)
    target = args.platform or current_platform()
    if target == "android":
        return cmd_apk(args)
    if target != current_platform():
        fail(f"para exportar a {target} hay que hacerlo desde {target} (o con GitHub Actions: "
             "Actions -> Nioro Build -> Run workflow, que genera Windows, Mac y Android a la vez)")

    name = args.name or meta.get("name") or game.name.replace("-", " ").title()
    slug = slugify(name)
    version = meta.get("version", args.version)
    app_id = args.id or meta.get("id") or f"com.nioro.{slug.replace('-', '')}"
    out = Path(args.out).resolve()
    out.mkdir(parents=True, exist_ok=True)
    player = build_release()
    work = Path(tempfile.mkdtemp(prefix="nioro-export-"))

    if target == "windows":
        folder = work / name
        folder.mkdir()
        shutil.copy2(player, folder / f"{name}.exe")
        stage_game(game, folder / "game")
        (folder / "LEEME.txt").write_text(
            f"{name}\r\n\r\nPara jugar: abre \"{name}.exe\".\r\n"
            "Si Windows muestra \"Windows protegio su PC\": pulsa \"Mas informacion\" y luego \"Ejecutar de todas formas\".\r\n"
            "Teclas: Esc = volver al menu, F11 = pantalla completa.\r\n", encoding="utf-8")
        dest = out / f"{slug}-windows.zip"
        with zipfile.ZipFile(dest, "w", zipfile.ZIP_DEFLATED) as z:
            for f in folder.rglob("*"):
                z.write(f, f.relative_to(work))
    elif target == "mac":
        app = work / "dmg" / f"{name}.app"
        (app / "Contents" / "MacOS").mkdir(parents=True)
        (app / "Contents" / "Resources").mkdir(parents=True)
        exe = slug
        shutil.copy2(player, app / "Contents" / "MacOS" / exe)
        os.chmod(app / "Contents" / "MacOS" / exe, 0o755)
        stage_game(game, app / "Contents" / "Resources" / "game")
        (app / "Contents" / "Info.plist").write_text(
            INFO_PLIST.format(name=name, exe=exe, app_id=app_id, version=version), encoding="utf-8")
        # Firma "ad-hoc": necesaria para que se abra en Mac con chip Apple.
        if shutil.which("codesign"):
            run(["codesign", "--force", "--deep", "--sign", "-", app])
        if shutil.which("hdiutil"):
            os.symlink("/Applications", work / "dmg" / "Aplicaciones")
            dest = out / f"{slug}-mac.dmg"
            if dest.exists():
                dest.unlink()
            if run(["hdiutil", "create", "-volname", name, "-srcfolder", work / "dmg", "-ov", "-format", "UDZO", dest]) != 0:
                fail("no se pudo crear el .dmg")
        else:
            dest = out / f"{slug}-mac.zip"
            shutil.make_archive(str(dest.with_suffix("")), "zip", work / "dmg")
    else:
        folder = work / slug
        folder.mkdir()
        shutil.copy2(player, folder / slug)
        os.chmod(folder / slug, 0o755)
        stage_game(game, folder / "game")
        dest = out / f"{slug}-linux.tar.gz"
        with tarfile.open(dest, "w:gz") as t:
            t.add(folder, arcname=slug)

    shutil.rmtree(work, ignore_errors=True)
    info(f"Listo: {dest}")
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
    meta = game_meta(game)
    sdk = android_sdk()
    if not sdk:
        fail("no se encontro el Android SDK. Instala Android Studio (o las command-line tools) "
             "y define ANDROID_HOME. Ver docs/android.md")
    (ANDROID_DIR / "local.properties").write_text(f"sdk.dir={sdk.as_posix()}\n", encoding="utf-8")

    name = args.name or meta.get("name") or game.name.replace("-", " ").title()
    slug = re.sub(r"[^a-z0-9]", "", name.lower()) or "juego"
    app_id = args.id or meta.get("id") or f"com.nioro.{slug}"
    version = meta.get("version", args.version)
    staged = Path(tempfile.mkdtemp(prefix="nioro-apk-")) / "game"
    stage_game(game, staged)
    variant = "Release" if args.release else "Debug"

    gradlew = ANDROID_DIR / ("gradlew.bat" if os.name == "nt" else "gradlew")
    gradle = [str(gradlew)] if gradlew.exists() else [shutil.which("gradle") or "gradle"]
    props = [f"-PnioroGame={staged}", f"-PnioroAppName={name}", f"-PnioroAppId={app_id}",
             f"-PnioroVersion={version}"]
    if (meta.get("android") or {}).get("installPermission"):
        props.append("-PnioroInstallPerm=true")
    if getattr(args, "legacy_jni", False):
        props.append("-PnioroLegacyJni=true")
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
    dest = dest_dir / (f"{slugify(name)}-android.apk" if args.release or getattr(args, "platform", None) else f"{slug}-{variant.lower()}.apk")
    shutil.copy2(apks[0], dest)
    info(f"APK listo: {dest}")
    info("Instalalo con: adb install -r " + str(dest))
    return 0


# ---------------------------------------------------------------------------
def cmd_plantilla(args: argparse.Namespace) -> int:
    """Compila la plantilla de Android que usa el boton "Compilar APK" de la app."""
    ns = argparse.Namespace(game=str(ROOT / "examples" / "hola-cubo"), name="NioroPlantilla", id="com.nioro.plantilla",
                            version="1.0", release=True, keystore=None, key_alias="nioro", out=str(ROOT / "dist"),
                            legacy_jni=True, platform=None)
    if cmd_apk(ns) != 0:
        return 1
    produced = ROOT / "dist" / "nioroplantilla-android.apk"
    dest = ROOT / "dist" / "plantilla.apk"
    shutil.move(str(produced), str(dest))
    info(f"Plantilla lista: {dest}")
    return 0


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

    e = sub.add_parser("export", help="crea el instalable: Windows .zip, Mac .dmg, Linux .tar.gz o Android .apk")
    e.add_argument("game")
    e.add_argument("--platform", choices=["windows", "mac", "linux", "android"], help="por defecto, este sistema")
    e.add_argument("--name")
    e.add_argument("--id")
    e.add_argument("--version", default="1.0")
    e.add_argument("--release", action="store_true")
    e.add_argument("--keystore")
    e.add_argument("--key-alias", default="nioro")
    e.add_argument("--out", default=str(ROOT / "dist"))
    e.set_defaults(fn=cmd_export)

    m = sub.add_parser("materials", help="explora la biblioteca de materiales")
    m.add_argument("rest", nargs=argparse.REMAINDER)
    m.set_defaults(fn=cmd_materials)

    sub.add_parser("doctor", help="revisa las herramientas instaladas").set_defaults(fn=cmd_doctor)
    sub.add_parser("plantilla", help="compila la plantilla de Android para 'Compilar APK'").set_defaults(fn=cmd_plantilla)

    args = p.parse_args()
    return args.fn(args)


if __name__ == "__main__":
    sys.exit(main())
