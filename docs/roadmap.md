# Hoja de ruta

## Fase 1 — Base ✅ (v0.1)
- [x] Estructura del repositorio, CMake, pruebas, integración continua
- [x] Render PBR en GPU (OpenGL ES 3.0), cielo, niebla, tonemapping
- [x] 64.000 materiales procedurales + buscador
- [x] JavaScript integrado (QuickJS) con API de escena, materiales y entrada
- [x] Reproductor de PC y reproductor Android nativo
- [x] Comando `nioro apk` y compilación de APK en GitHub Actions
- [x] 3 ejemplos (hola-cubo, materiales, juego-esquiva)

## Fase 1.5 — Juegos como Color Flow ✅ (v0.2)
- [x] Formas planas 2D (cuadro, disco, arco) y cámara 2D
- [x] Colores puros (`unlit`) y fondo liso
- [x] Interfaz: texto, rectángulos y botones
- [x] Guardar datos (`storage`)
- [x] Ejemplo `pelota-colores`

## Fase 1.6 — Todo desde cero ✅ (v0.3)
- [x] Fuente propia con tildes y ñ
- [x] Lector PNG y descompresor DEFLATE propios; sprites e imágenes en código
- [x] Audio propio: mezclador, sintetizador, música con notas, WAV; ALSA (Linux) y OpenSL ES (Android)
- [x] Partículas con formas (estrella, corazón, anillo...)
- [x] Física: esferas y cajas, rebotes, fricción, suelo, triggers, rayos, plataformas cinemáticas
- [x] Multitáctil, arrastrar y joystick táctil
- [x] Ejemplos `mascota` y `aventura-3d`

## Fase 1.7 — Instalable en todas partes ✅ (v0.4)
- [x] Windows, Mac (Intel + Apple Silicon) y Linux con OpenGL 3.3 y cargador propio
- [x] Sonido en Windows (WinMM) y Mac (CoreAudio)
- [x] `nioro export`: Windows .zip, Mac .dmg, Linux .tar.gz, Android .apk
- [x] App "Nioro Juegos" con menú y cambio de juego (Esc / Atrás)
- [x] Página de descargas automática en GitHub Releases

## Fase 1.8 — La aplicación Nioro Motor Grap ✅ (v0.5)
- [x] App instalable (Windows, Mac, Android, Linux) con proyectos y plantillas
- [x] Editor de código: colores, selección, deshacer, portapapeles, teclado en pantalla
- [x] Jugar desde el editor y volver; errores marcados en el código
- [x] Biblioteca: materiales con vista previa 3D, sonidos, formas, partículas
- [x] Ayuda de la API dentro de la app
- [x] Exportar a Windows / Mac / Linux desde la app
- [x] Compilar APK desde la app (v0.6)

## Fase 1.9 — IA, animaciones y gran biblioteca ✅ (v0.6)
- [x] Compilador de APK propio: ZIP, manifiesto binario, SHA-256, RSA, firma v2
- [x] Asistente Nioro IA (Claude Opus 5.5) en globo flotante animado
- [x] Internet nativo (`net.request`)
- [x] Animaciones en toda la app y biblioteca `anim`
- [x] Biblioteca de 113.568 objetos, animaciones, texturas, físicas y efectos
- [x] Interfaz con el estilo de Nioro Box: formas suaves, fuente fina y 2.048 widgets (`estilo`)

## Fase 2 — Render avanzado
- [ ] Sombras (shadow mapping) y varias luces (puntuales, focos)
- [ ] Carga de modelos glTF 2.0 y texturas PNG/JPG/KTX2
- [ ] Mapas de normales procedurales (relieve en piedra, ladrillo, madera)
- [ ] Post-proceso: bloom (para el neón), FXAA, SSAO
- [ ] Instancing (miles de objetos con una sola llamada)
- [ ] Backend Vulkan

## Fase 3 — Motor de juego
- [x] Física (colisiones, gravedad, cuerpos rígidos)
- [x] Audio (efectos y música)
- [x] Texto y UI nativa en pantalla (botones, menús, marcadores)
- [x] Sprites 2D (tilemaps pendiente)
- [x] Guardar partida / preferencias
- [ ] Módulos JS (`import`) y recarga en caliente

## Fase 4 — Biblioteca
- [ ] Más familias de materiales y presets por estilo (realista, cartoon, low-poly)
- [ ] Biblioteca de formas y prefabs (árboles, rocas, edificios, vehículos)
- [ ] Plantillas: plataformas, carreras, puzzle, shooter, app de utilidades
- [ ] Integrar recursos de los juegos y apps existentes del autor

## Fase 5 — Editor
- [ ] Editor visual nativo (escena, inspector, explorador de recursos, galería de materiales)
- [ ] **Botón "Compilar APK"** dentro del editor (usa `nioro apk`)
- [ ] Consola y depurador de JavaScript

## Fase 6 — Más plataformas
- [x] Windows y macOS
- [ ] iOS
- [ ] Compilar el APK desde el propio móvil
