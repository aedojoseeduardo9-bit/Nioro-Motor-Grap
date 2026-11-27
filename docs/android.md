# Android y APK

El APK es **100% nativo**: usa `android.app.NativeActivity`, que carga directamente
`libnioro_player.so` (C++). No hay código Java/Kotlin, ni WebView, ni HTML. El juego
(`main.js` y sus recursos) se copia dentro del APK en `assets/game/`.

- Gráficos: EGL + OpenGL ES 3.0 (el 99% de los móviles Android en uso lo soportan).
- Arquitecturas: `arm64-v8a`, `armeabi-v7a`, `x86_64`.
- Android mínimo: 7.0 (API 24).

## Opción 1: en la nube (sin instalar nada)

1. Sube tu juego al repositorio (por ejemplo `games/mi-juego/main.js`).
2. En GitHub ve a **Actions → Nioro Build → Run workflow**.
3. Escribe la carpeta (`games/mi-juego`) y el nombre de la app.
4. Al terminar, descarga el APK en **Artifacts → apk**.

## Opción 2: en tu PC

Requisitos: Java 17+, Android SDK y NDK (lo más fácil es instalar Android Studio y, en
*SDK Manager → SDK Tools*, marcar **NDK** y **CMake**). Define `ANDROID_HOME` si no lo detecta.

```bash
python3 tools/nioro.py doctor
```

```bash
python3 tools/nioro.py apk games/mi-juego --name "Mi Juego" --id com.miempresa.mijuego
```

El APK aparece en `dist/`. Para instalarlo con el móvil conectado por USB:

```bash
adb install -r dist/mijuego-debug.apk
```

## Versión de publicación (Google Play)

Crea una vez tu clave de firma (guárdala bien: sin ella no puedes actualizar la app):

```bash
keytool -genkey -v -keystore mi-clave.jks -alias nioro -keyalg RSA -keysize 2048 -validity 10000
```

```bash
NIORO_KEYSTORE_PASSWORD='tu-contraseña' python3 tools/nioro.py apk games/mi-juego --release --keystore mi-clave.jks
```

Sin `--keystore`, el APK se firma con la clave de depuración: se puede instalar y probar,
pero no subir a Google Play.

## Compilar APK dentro de la app

El botón **Exportar → Compilar APK** de Nioro Motor Grap crea el APK sin Android Studio:
toma una plantilla (el reproductor del motor ya compilado, que viaja dentro de la app), le
pone tu juego, cambia el nombre y el identificador (`com.nioro.<nombre>`) y lo firma con
**APK Signature Scheme v2**. Todo está escrito desde cero (ZIP, manifiesto binario, SHA-256,
RSA) en `engine/src/android/ApkBuilder.cpp`, y en cada compilación de GitHub se comprueba con
`apksigner`, la herramienta oficial de Google.

La firma usa la **clave de pruebas de Nioro** (pública, como la "debug key" de Android): sirve
para instalar y compartir tus juegos. Para Google Play, compila con tu propia clave:

```bash
python3 tools/nioro.py apk games/mi-juego --release --keystore mi-clave.jks
```

También desde la terminal, con la plantilla:

```bash
./build/tools/materials/nioro-apk dist/plantilla.apk games/mi-juego mi-juego.apk --name "Mi Juego"
```
