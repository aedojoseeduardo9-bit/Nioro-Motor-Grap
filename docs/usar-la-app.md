# Usar Nioro Motor Grap

## 1. Proyectos
Al abrir la app ves **Mis proyectos**. Pulsa **+ Nuevo proyecto**, escribe un nombre y elige
una plantilla:

| Plantilla | Para empezar un juego como... |
|---|---|
| Vacío 3D / Vacío 2D | desde cero |
| Pelota de Colores | Color Flow (2D, toca para saltar) |
| Mascota | Pocket Pip (mascota virtual, pixel art) |
| Aventura 3D | Star Nova (islas, física, joystick) |
| Esquiva, Galería de materiales | arcade 3D y pruebas de materiales |

## 2. Editor
- Escribe el código JavaScript del juego (`main.js`). Colores, números de línea, selección.
- **▶ Jugar** (o **F5** / **Ctrl+R**): guarda y abre el juego. **Esc** (PC) o **Atrás** (Android)
  vuelve al editor. Si el juego tiene un error, se ve arriba en rojo y, al volver, el editor
  marca la línea.
- **Ctrl+S** guardar, **Ctrl+Z / Ctrl+Y** deshacer / rehacer, **Ctrl+C / X / V** copiar,
  cortar, pegar, **Ctrl+D** duplicar línea, **Ctrl+A** seleccionar todo. En Mac, **Cmd** sirve igual.
- **+** crea otro archivo `.js`; se carga desde `main.js` con `nioro.include("archivo2.js");`.
- **A- / A+** cambian el tamaño de la letra. En Android hay teclado en pantalla
  (botón **Teclado** para ocultarlo o mostrarlo).

## 3. Biblioteca
Pestañas **Materiales, Objetos, Animaciones, Texturas, Físicas, Efectos y Sonidos**: más de
177.000 elementos con buscador, vista previa animada en 3D y botón **Insertar en el código**.
Ver [biblioteca.md](biblioteca.md).

## 4. Ayuda
La referencia completa de la API de JavaScript, dentro de la app.

## 5. Exportar
- **Compilar APK**: crea el `.apk` de tu juego **dentro de la app**, sin Android Studio ni
  internet. En PC queda en `Documentos/Nioro Motor Grap/Exportados`; en Android se guarda en
  `Descargas/Nioro` y se abre el instalador (Android 10 o más nuevo).
- **Windows / Mac / Linux**: crea un `.zip` con tu juego listo para jugar en ese sistema.

## 6. Asistente Nioro IA (el globo flotante)
Toca el globo naranja: se abre el chat con **Nioro IA**, que usa **Claude Opus 5.5** de Anthropic.
- La primera vez pide tu **clave de API** de Anthropic (créala en console.anthropic.com →
  API Keys). Se guarda solo en tu dispositivo. Las preguntas se cobran en tu cuenta de Anthropic.
- Con **"Enviar mi código"** activado, la IA ve el archivo que estás editando.
- En sus respuestas, los bloques de código tienen **Insertar en el código** y **Copiar**.
- Puedes arrastrar el globo; al soltarlo se pega al borde más cercano.
