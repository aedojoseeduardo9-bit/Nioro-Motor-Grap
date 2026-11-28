# Biblioteca de Nioro Motor Grap

Todo se genera combinando variantes, como los materiales: no son archivos, así que no ocupan
espacio en el APK y se crean al instante. Total: **115.616 elementos + 64.000 materiales**.

| Categoría | Combinaciones | Cantidad |
|---|---|---|
| Objetos | 31 familias × 8 formas × 12 temas × 5 tamaños × 4 estilos | 59.520 |
| Animaciones | 48 movimientos × 8 velocidades × 6 intensidades × 5 curvas | 11.520 |
| Texturas | 24 patrones × 16 paletas × 5 escalas × 4 variantes | 7.680 |
| Físicas | 24 tipos × 8 masas × 6 rebotes × 6 gravedades × 4 fricciones | 27.648 |
| Efectos | 30 tipos × 12 colores × 5 tamaños × 4 cantidades | 7.200 |
| Interfaz | 16 widgets × 4 temas × 4 aspectos × 8 colores | 2.048 |
| Materiales PBR | 20 familias × 8 tintes × 5 tonos × 5 acabados × 4 escalas × 4 edades | 64.000 |

## Objetos
**Familias:** Árbol, Arbusto, Flor, Roca, Colina, Nube, Casa, Torre, Muralla, Valla, Puente, Farola,
Caja, Cofre, Barril, Moneda, Gema, Trofeo, Vida, Plataforma, Trampa, Trampolín, Mesa, Silla, Cama,
Vehículo, Cohete, Robot, Personaje, Enemigo, Planeta (8 formas cada una, p. ej. Árbol: Pino,
Redondo, Palmera, Abeto, Sauce, Seco, Frutal, Bonsái).

**Temas:** Natural, Otoño, Invierno, Desierto, Fantasía, Noche, Pastel, Neón, Dorado, Ruinas, Caramelo, Espacial.
**Tamaños:** Diminuto, Pequeño, Normal, Grande, Enorme. **Estilos:** Clásico, Redondeado, Bloques, Caricatura.

## Animaciones
Girar (Y, X, Z), Flotar, Rebotar, Latir, Respirar, Balancear, Cabecear, Temblar, Orbitar, Ocho,
Saltar, Aplastar, Gelatina, Parpadear, Desvanecer, Aparecer, Desaparecer, Crecer, Encoger, Caer,
Lanzar, Péndulo, Hélice, Moneda, Hoja que cae, Ola, Zigzag, Ir y volver (X, Y, Z), Espiral,
Terremoto, Mareo, Saludar, Asentir, Negar, Tambalear, Elástico, Pulso de color, Arcoíris,
Destello, Rodar, Voltereta, Vuelta, Deriva, Latido doble.
Se suman al movimiento propio del objeto, así que puedes moverlo y animarlo a la vez.

## Texturas
Degradado, Rayas, Rayas diagonales, Cuadros, Lunares, Ladrillos, Baldosas, Madera, Mármol, Nubes,
Piedra, Hierba, Agua, Lava, Estrellas, Hexágonos, Escamas, Tela, Circuito, Ruido, Ondas, Rombos,
Corazones, Camuflaje — con 16 paletas (Fuego, Océano, Bosque, Tierra, Nieve, Lava, Dulce, Noche,
Oro, Hielo, Neón, Arena, Piedra, Uva, Menta, Retro).

## Físicas
Pelota de goma, Pelota de tenis, Bola de bolos, Globo, Pluma, Caja de madera, Caja de metal,
Bloque de hielo, Piedra, Gelatina, Saltarín, Nube, Moneda, Barril, Neumático, Cohete, Hoja,
Burbuja, Bala de cañón, Corcho, Esponja, Dado, Canica, Personaje — con gravedad de la Tierra, la
Luna, Marte, Júpiter, sin gravedad o al revés.

## Efectos
Explosión, Fuegos artificiales, Chispas, Humo, Fuego, Burbujas, Corazones, Estrellas, Confeti,
Lluvia, Nieve, Polvo, Destellos mágicos, Rayo, Hojas, Pétalos, Brillo, Monedas, Vapor,
Salpicadura, Portal, Aura, Estela, Cometa, Sueño, Curación, Lava, Veneno, Cristales, Electricidad.

## Interfaz (estilo Nioro Box)
La estética del panel Nioro Box de Nioro Launcher: fondo violeta oscuro con halo, tarjetas de
esquinas suaves con un borde muy tenue, títulos pequeños de color, números grandes y finos,
anillos, barras y botones redondos. Se dibuja en 2D encima del juego, en cada frame.

Widgets: Reloj, Reloj analógico, Reloj en palabras, Calendario, Progreso (día, semana, mes, año),
Batería, Estadística (con gráfica), Música, Tiempo, Próximas horas, Temporizador, Contador, Lista,
Nota, Atajos y Frase. Temas: Violeta, Negro, Azul noche y Grafito. Aspectos: Original (con borde),
Redondeado, Plano y Contenido (sin tarjeta). Colores: Morado, Rosa, Azul, Cian, Verde, Naranja,
Amarillo y Rojo.

```js
nioro.onUpdate(() => {
  estilo.usar({ tema: "Violeta", acento: "Morado" });
  estilo.fondo();                                             // fondo del tema en toda la pantalla
  biblioteca.dibujar("Reloj/Violeta/Original/Morado", 20, 20, 380, 190);
  const toque = biblioteca.dibujar("Música", 20, 230, 420, 200, { titulo: "Mi canción", sonando: true });
  if (toque === "reproducir") pausar();                       // los widgets devuelven lo que se tocó
});
```

Cada widget acepta datos propios (si no se dan, muestra un ejemplo): `Música` → `titulo, artista,
progreso, sonando`; `Tiempo` → `cielo, temperatura, descripcion, detalle, lugar`; `Contador` → `valor`;
`Temporizador` → `valor (0..1), texto`; `Lista` → `items, hechos`; `Batería` → `valor, estado`;
`Estadística` → `titulo, valor, unidad, valores`; `Nota` → `texto`; `Atajos` → `iconos`;
`Frase` → `frase, frase2, autor`. `estilo.tamano("Reloj")` da su tamaño recomendado.

Las piezas sueltas están en `estilo` (ver [api-javascript.md](api-javascript.md#estilo-nioro-box-estilo)),
y en el editor, la pestaña **Interfaz** de la Biblioteca los muestra en vivo.
Ejemplo completo con páginas: [`examples/panel`](../examples/panel/main.js).

## Ampliarla
Todo está en `engine/src/script/Biblioteca.js`. Para añadir una familia de objetos, una
animación o un patrón, se agrega una línea en su tabla y se ejecuta:

```bash
python3 tools/gen_js_inc.py
```

Ejemplo de todo junto: [`examples/biblioteca`](../examples/biblioteca/main.js).
