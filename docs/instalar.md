# Instalar en Windows, Mac y Android

Cada vez que se sube un cambio, GitHub compila la app **Nioro Juegos** (un menú con todos
los juegos) y la deja en la página de descargas:

**https://github.com/aedojoseeduardo9-bit/Nioro-Motor-Grap/releases/tag/nioro-ultima**

| Sistema | Archivo | Cómo se instala |
|---|---|---|
| **Windows 10/11** | `nioro-juegos-windows.zip` | Descomprímelo y abre `Nioro Juegos.exe`. Si aparece *"Windows protegió su PC"*: **Más información → Ejecutar de todas formas** (sale porque la app no está firmada con un certificado de pago). |
| **Mac** (Intel y Apple M1/M2/M3/M4, macOS 11 o más nuevo) | `nioro-juegos-mac.dmg` | Abre el `.dmg` y arrastra la app a **Aplicaciones**. La primera vez: **clic derecho en la app → Abrir**. En macOS 15: *Ajustes del Sistema → Privacidad y seguridad → Abrir igualmente*. |
| **Android** 7 o más nuevo | `nioro-juegos-android.apk` | Descárgalo en el teléfono y ábrelo. Android pedirá permiso para *instalar apps de origen desconocido*. |
| **Linux** | `nioro-juegos-linux.tar.gz` | Descomprímelo y ejecuta `nioro-juegos`. |

Controles: en PC, **Esc** vuelve al menú y **F11** pone pantalla completa. En Android, el
botón **Atrás** vuelve al menú.

## Hacer el instalable de tu propio juego

### En la nube (sin instalar nada)
1. Sube tu juego al repositorio (por ejemplo `games/mi-juego/main.js`).
2. GitHub → **Actions → Nioro Build → Run workflow**.
3. Escribe la carpeta (`games/mi-juego`) y, si quieres, el nombre de la app.
4. Al terminar, en **Artifacts** están `windows`, `mac`, `android` y `linux`.

### En tu computadora
Cada sistema hace su propio instalable (Windows en Windows, Mac en Mac):

```bash
python3 tools/nioro.py export games/mi-juego
```

```bash
python3 tools/nioro.py export games/mi-juego --platform android
```

Los archivos quedan en `dist/`.

### Nombre, id y varios juegos en una app: `nioro.json`
Pon un archivo `nioro.json` junto a `main.js`:

```json
{
  "name": "Mi Juego",
  "id": "com.miempresa.mijuego",
  "version": "1.0",
  "include": { "nivel-extra": "../otro-juego" }
}
```

`include` copia otros juegos dentro de la app (en `juegos/<nombre>`) para abrirlos con
`nioro.loadGame("juegos/nivel-extra")`. Así funciona el menú `examples/menu`.

## Lo que falta para publicar en tiendas
- **Windows / Mac sin avisos**: hace falta un certificado de firma (Windows) o una cuenta de
  Apple Developer (Mac, 99 USD/año) para firmar y "notarizar" la app.
- **Google Play**: usa `--release --keystore` (ver [android.md](android.md)).
- **iPhone / iPad**: aún no (está en la hoja de ruta).
