# Biblioteca de Nioro Motor Grap

Todo se genera combinando variantes, como los materiales: no son archivos, así que no ocupan
espacio en el APK y se crean al instante. Total: **113.568 elementos + 64.000 materiales**.

| Categoría | Combinaciones | Cantidad |
|---|---|---|
| Objetos | 31 familias × 8 formas × 12 temas × 5 tamaños × 4 estilos | 59.520 |
| Animaciones | 48 movimientos × 8 velocidades × 6 intensidades × 5 curvas | 11.520 |
| Texturas | 24 patrones × 16 paletas × 5 escalas × 4 variantes | 7.680 |
| Físicas | 24 tipos × 8 masas × 6 rebotes × 6 gravedades × 4 fricciones | 27.648 |
| Efectos | 30 tipos × 12 colores × 5 tamaños × 4 cantidades | 7.200 |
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

## Ampliarla
Todo está en `engine/src/script/Biblioteca.js`. Para añadir una familia de objetos, una
animación o un patrón, se agrega una línea en su tabla y se ejecuta:

```bash
python3 tools/gen_js_inc.py
```

Ejemplo de todo junto: [`examples/biblioteca`](../examples/biblioteca/main.js).
