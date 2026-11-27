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

## Fase 2 — Render avanzado
- [ ] Sombras (shadow mapping) y varias luces (puntuales, focos)
- [ ] Carga de modelos glTF 2.0 y texturas PNG/JPG/KTX2
- [ ] Mapas de normales procedurales (relieve en piedra, ladrillo, madera)
- [ ] Post-proceso: bloom (para el neón), FXAA, SSAO
- [ ] Instancing (miles de objetos con una sola llamada)
- [ ] Backend Vulkan

## Fase 3 — Motor de juego
- [ ] Física (colisiones, gravedad, cuerpos rígidos)
- [ ] Audio (efectos y música)
- [ ] Texto y UI nativa en pantalla (botones, menús, marcadores)
- [ ] Sistema 2D (sprites, tilemaps) para juegos 2D y apps
- [ ] Guardar partida / preferencias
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
- [ ] Windows y macOS (ANGLE / Vulkan / Metal)
- [ ] iOS
- [ ] Compilar el APK desde el propio móvil
