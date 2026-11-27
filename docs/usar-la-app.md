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
- **Materiales**: busca entre los 64.000 (`oro`, `madera nogal`, `mármol pulido`...), mira la
  vista previa 3D y pulsa **Insertar en el código**.
- **Sonidos**: escucha los efectos y insértalos.
- **Formas** y **Partículas**: vista previa y código listo para pegar.

## 4. Ayuda
La referencia completa de la API de JavaScript, dentro de la app.

## 5. Exportar
- **Windows / Mac / Linux**: crea un `.zip` con tu juego listo para jugar en ese sistema
  (carpeta `Documentos/Nioro Motor Grap/Exportados`).
- **Android (APK)**: por ahora con GitHub Actions; el botón dentro de la app es el siguiente paso.
