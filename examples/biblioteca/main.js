// Galería de la biblioteca: objetos, animaciones, texturas, físicas y efectos.
// Pulsa ESPACIO (o toca) para cambiar el tema de todos los objetos.
const B = biblioteca;
console.log("Biblioteca:", B.objetos.count, "objetos,", B.animaciones.count, "animaciones,",
            B.texturas.count, "texturas,", B.fisicas.count, "físicas,", B.efectos.count, "efectos. Total:", B.total);
console.log("buscar('arbol otoño grande') ->", B.objetos.nombre(B.objetos.buscar("arbol otoño grande")));
console.log("buscar('cohete ovni neon') ->", B.objetos.nombre(B.objetos.buscar("cohete ovni neon")));
console.log("buscar('flotar rapida') ->", B.animaciones.nombre(B.animaciones.buscar("flotar rapida")));

scene.camera.set([0, 15, 26], [0, 0, 2], 48);
scene.light.set([-0.5, -1, -0.45], [1, 0.96, 0.9], 3);
scene.environment.sky([0.25, 0.45, 0.85], [0.85, 0.85, 0.95], [0.4, 0.38, 0.35]);
const suelo = scene.create("cube", { scale: [40, 1, 30], position: [0, -0.5, 0], material: "Baldosa/Gris/Claro/Grande", body: { static: true } });

const ANIMS = ["Flotar/Lenta/Suave", "Girar/Tranquila/Suave", "Balancear/Normal/Media", "Respirar/Normal/Media", "Rebotar/Lenta/Suave", "Latir/Normal/Suave", "Gelatina/Normal/Media", "Mareo/Lenta/Media"];
let tema = 0, objetos = [];
function poner() {
  for (const o of objetos) o.destroy();
  objetos = [];
  B.objetos.dims[0].v.forEach((familia, i) => {
    const x = (i % 8 - 3.5) * 3.6, z = (Math.floor(i / 8) - 1.5) * 4;
    const tamano = familia === "Colina" || familia === "Planeta" || familia === "Torre" ? "Pequeño" : familia === "Moneda" || familia === "Gema" || familia === "Vida" || familia === "Flor" ? "Grande" : "Normal";
    const o = B.crear(familia + " " + ["Natural", "Otoño", "Invierno", "Fantasía", "Caramelo", "Neón", "Dorado", "Espacial"][tema] + " " + tamano,
                      { position: [x, familia === "Nube" || familia === "Planeta" ? 1.5 : 0, z] });
    B.animar(o, ANIMS[i % ANIMS.length]);
    objetos.push(o);
  });
}
poner();

// Texturas en cubos (fila delantera) y físicas (pelotas que caen).
for (let i = 0; i < 8; ++i) {
  const cubo = scene.create("cube", { position: [(i - 3.5) * 3.6, 0.6, 9], scale: 1.2, unlit: false, material: "Plástico/Blanco/Muy Claro" });
  cubo.setImage(B.textura(["Madera/Tierra", "Ladrillos/Fuego", "Mármol/Nieve", "Lunares/Dulce", "Hexágonos/Neón", "Estrellas/Noche", "Agua/Océano", "Camuflaje/Bosque"][i]));
  B.animar(cubo, "Girar/Lenta/Sutil");
}
const fisicas = ["Pelota de goma", "Bola de bolos", "Saltarín/Luna", "Globo", "Pelota de tenis", "Canica/Superrebote", "Gelatina", "Burbuja"];
fisicas.forEach((f, i) => {
  const b = scene.create("sphere", { position: [(i - 3.5) * 3.6, 6 + i * 0.3, 12], scale: 0.7, material: "Plástico/" + ["Rojo", "Negro", "Amarillo", "Azul", "Verde", "Morado", "Naranja", "Blanco"][i] + "/Pulido" });
  B.aplicarFisica(b, f);
});
B.efecto("Fuego/Fuego/Grande", [-15, 0, 11]);
B.efecto("Destellos mágicos/Magia", [15, 1, 11]);

let t = 0;
nioro.onUpdate((dt) => {
  t += dt;
  if (input.tapped || input.keyPressed("Space")) { tema = (tema + 1) % 8; poner(); B.efecto("Confeti/Arcoíris/Grande/Muchas", [0, 4, 0]); audio.play("ganar"); }
  if (Math.floor(t * 0.5) !== Math.floor((t - dt) * 0.5)) B.efecto("Fuegos artificiales/" + ["Oro", "Amor", "Neón", "Magia"][Math.floor(t) % 4] + "/Normal", [(Math.random() - 0.5) * 20, 7, -6]);
  const W = nioro.width, s = Math.min(W, nioro.height) / 720;
  ui.text("Biblioteca: " + B.total.toLocaleString("es") + " elementos + " + materials.count.toLocaleString("es") + " materiales", 20 * s, 20 * s, { size: 22 * s, shadow: true });
  ui.text("ESPACIO / toque: cambiar tema", 20 * s, 56 * s, { size: 14 * s, shadow: true, color: [1, 1, 1, 0.8] });
});
