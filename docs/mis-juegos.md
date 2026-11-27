# Mis juegos y el motor

El objetivo de Nioro Motor Grap es poder hacer juegos **iguales, parecidos o distintos** a los
que ya existen en este GitHub, e ir añadiendo a la biblioteca lo que cada juego necesite.

| Juego | Cómo está hecho hoy | Tipo |
|---|---|---|
| **Color Flow** | Kotlin, todo dibujado a mano en un Canvas de Android | 2D: toca para saltar, anillos de colores, niveles, modo infinito, multijugador local, modo Aventura de plataformas |
| **Star Nova** | Godot 4 (GDScript) | 3D de mundo abierto: la ardilla Pip, islas flotantes, misiones, enemigos, tiendas, día y noche |
| **Pocket Pip** | Godot 4 (GDScript) | Mascota virtual 2D: comer, bañarse, dormir, ropa, casa y minijuegos |

## Qué puede hacer ya el motor y qué falta

### Estilo Color Flow (2D arcade)
| Necesita | Estado |
|---|---|
| Formas planas: discos, anillos de colores, barras | ✅ `disc`, `arc`, `quad` |
| Cámara 2D que sigue a la pelota | ✅ `scene.camera.set2D` |
| Colores puros y fondo liso | ✅ `unlit`, `environment.background` |
| Puntos, menús y botones | ✅ `ui.text`, `ui.button` (fuente de píxeles) |
| Récord y progreso | ✅ `storage` |
| Toque / tecla en el frame exacto | ✅ `input.tapped`, `input.keyPressed` |
| Sonido y música | ⏳ pendiente |
| Partículas (explosión al morir, estelas) | ⏳ pendiente |
| Fuente bonita con tildes | ⏳ pendiente |
| Editor de niveles y archivos de niveles | ⏳ pendiente |
| Multijugador por Wi-Fi | ⏳ pendiente |

Ejemplo que ya funciona: [`examples/pelota-colores`](../examples/pelota-colores/main.js).

### Estilo Star Nova (3D de aventura)
| Necesita | Estado |
|---|---|
| Escena 3D, cámara, luz, cielo, niebla, materiales PBR | ✅ |
| Personaje con modelo 3D y animaciones (glTF) | ⏳ fase 2 |
| Sombras | ⏳ fase 2 |
| Física y colisiones (saltar, caminar sobre islas) | ⏳ fase 3 |
| Joystick táctil en pantalla | ⏳ fase 3 |
| Sonido, música, diálogos | ⏳ fase 3 |
| Mundos grandes (cargar y descargar zonas) | ⏳ fase 4 |

### Estilo Pocket Pip (mascota virtual 2D)
| Necesita | Estado |
|---|---|
| Interfaz con botones y textos | ✅ básica |
| Guardar el estado de la mascota | ✅ `storage` |
| Imágenes / sprites (PNG) y animaciones 2D | ⏳ pendiente |
| Arrastrar objetos con el dedo | ⏳ pendiente |
| Sonidos | ⏳ pendiente |
| Notificaciones y tiempo real (hambre que baja con las horas) | ⏳ pendiente |

## Sobre el código y los recursos de los juegos

Los ejemplos del motor están **escritos desde cero** en JavaScript; no se copió código ni
archivos de los juegos. **Color Flow es un repositorio privado** y este motor es
**público**, así que no se copia nada de él (niveles, sonidos, imágenes) sin permiso
explícito del dueño.
