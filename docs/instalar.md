# Instalar Nioro Motor Grap

Cada vez que se sube un cambio, GitHub compila **Nioro Motor Grap** (el motor con su editor)
y lo deja en la página de descargas:

**https://github.com/aedojoseeduardo9-bit/Nioro-Motor-Grap/releases/tag/nioro-ultima**

| Sistema | Archivo | Cómo se instala |
|---|---|---|
| **Windows 10/11** | `nioro-motor-grap-windows.zip` | Descomprímelo y abre `Nioro Motor Grap.exe`. Si aparece *"Windows protegió su PC"*: **Más información → Ejecutar de todas formas** (sale porque la app no está firmada con un certificado de pago). |
| **Mac** (Intel y Apple M1/M2/M3/M4, macOS 11 o más nuevo) | `nioro-motor-grap-mac.dmg` | Abre el `.dmg` y arrastra la app a **Aplicaciones**. La primera vez: **clic derecho en la app → Abrir**. En macOS 15: *Ajustes del Sistema → Privacidad y seguridad → Abrir igualmente*. |
| **Android** 7 o más nuevo | `nioro-motor-grap-android.apk` | Descárgalo en el teléfono y ábrelo. Android pedirá permiso para *instalar apps de origen desconocido*. |
| **Linux** | `nioro-motor-grap-linux.tar.gz` | Descomprímelo y ejecuta `nioro-motor-grap`. |

Cómo se usa: [usar-la-app.md](usar-la-app.md).

## Dónde se guardan tus proyectos
- **Windows**: `Documentos\Nioro Motor Grap\Proyectos` (lo exportado, en `Exportados`)
- **Mac / Linux**: `Documentos/Nioro Motor Grap/Proyectos`
- **Android**: dentro de la app.

Cada proyecto es una carpeta normal con `main.js`: puedes abrirla también con cualquier
editor de texto o subirla a GitHub.

## Instalables de tu juego sin la app (nube)
1. Sube tu juego al repositorio (por ejemplo `games/mi-juego/main.js`).
2. GitHub → **Actions → Nioro Build → Run workflow** y escribe la carpeta.
3. En **Artifacts** están `windows`, `mac`, `android` y `linux`.

## Desde la terminal
```bash
python3 tools/nioro.py export games/mi-juego
```

```bash
python3 tools/nioro.py export games/mi-juego --platform android
```

## Lo que falta para publicar en tiendas
- **Windows / Mac sin avisos**: hace falta un certificado de firma (Windows) o una cuenta de
  Apple Developer (Mac, 99 USD/año).
- **Google Play**: `--release --keystore` (ver [android.md](android.md)).
- **iPhone / iPad**: aún no.
