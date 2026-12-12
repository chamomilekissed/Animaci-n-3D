# PacMan 3D en primera persona (C + OpenGL 3.3)

Recorre el laberinto, come todas las bolitas y evita a los dos fantasmas. El rojo te persigue y el naranja patrulla las esquinas.
La cámara va en **primera persona**: ves cómo las bolitas vuelan hacia tu boca y
cómo las mandíbulas amarillas se cierran en cada mordida. Con la tecla **C**
cambias a **tercera persona** para ver a PacMan por fuera, con su boca animada.

Está basado en el juego **Breakout** del último capítulo de LearnOpenGL
("In Practice → 2D Game") y en los capítulos *Camera*, *Basic Lighting*,
*Light casters* y *Collision detection*.

## Controles

| Tecla | Acción |
|---|---|
| ↑ / ↓ | Seguir de frente / dar media vuelta |
| ← / → | Pedir un giro a la izquierda / derecha desde el rumbo de PacMan |
| C | Cambiar entre 1ª y 3ª persona |
| Enter | Jugar otra vez (después de ganar o perder) |
| Esc | Salir |

El marcador aparece en el título de la ventana. Bolita chica = 10 puntos,
bolita grande = 50.

## Archivos

| Archivo | Qué hace |
|---|---|
| `src/main.c` | Ventana, teclado y ciclo del juego |
| `src/juego.c/.h` | Mapa, movimiento, colisiones, comer bolitas y dibujo |
| `src/fantasma.c/.h` | Búsqueda de caminos, persecución, patrulla y contacto con el jugador |
| `src/camara.c/.h` | Cámara en primera y tercera persona (yaw/pitch) |
| `src/shader.c/.h` | Compilar shaders y mandarles datos |
| `src/shaders_fuente.c/.h` | Código GLSL (iluminación Phong, haces de luz y mandíbulas) |
| `src/malla.c/.h` | Cubo, esfera y cuadrado en la tarjeta de video |
| `src/matematicas.c/.h` | Vectores y matrices 4x4 |

## Cómo compilar (macOS)

Requisitos: `xcode-select --install` y `brew install glfw`.
GLAD (OpenGL 3.3 Core) va en `externo/glad/include` y `externo/glad/src`.

```
clang -std=c99 src/*.c externo/glad/src/glad.c -Iexterno/glad/include -I$(brew --prefix)/include -L$(brew --prefix)/lib -lglfw -framework OpenGL -o pacman3d
./pacman3d
```

En Linux: `gcc -std=c99 src/*.c externo/glad/src/glad.c -Iexterno/glad/include -lglfw -lGL -lm -ldl -o pacman3d`.
También se puede usar CMake: `cmake -S . -B build && cmake --build build`.

## Cómo funciona

1. **Mapa de texto → mundo 3D.** Cada carácter del mapa es una casilla de 1×1.
   `#` = pared (cubo azul), `.` = bolita, `o` = bolita grande, `P` = inicio.
2. **Primera persona.** La cámara se pone donde está PacMan, a la altura de
   los ojos, y mira según los ángulos yaw y pitch.
3. **Movimiento.** En el centro de cada casilla se comprueba el giro pendiente. Si hay paso, PacMan avanza al siguiente centro. La cámara acompaña el giro y el movimiento se mantiene alineado con el pasillo.
4. **Comer.** Cuando PacMan llega a una bolita, ésta vuela hacia la boca y se
   encoge mientras las mandíbulas se cierran; al terminar suma puntos.
5. **Mandíbulas.** En primera persona se dibuja encima de la escena un cuadrado
   de pantalla completa; el shader pinta dos curvas amarillas que se cierran.
6. **PacMan en tercera persona.** Es una esfera; el shader recorta una cuña
   para formar la boca y pinta de rojo oscuro el interior.

### Cómo elige su camino cada fantasma

En `src/fantasma.c`, `Fantasmas_Iniciar` coloca al rojo en (5, 7) y al naranja en (13, 13). Las coordenadas están en orden **(fila, columna)** y empiezan en cero. Durante los primeros tres segundos puedes moverte antes de que se active la persecución.

1. **Elegir la meta.** El rojo toma la casilla actual del jugador. El naranja visita (13, 1), (1, 1), (1, 13) y (13, 13) en ese orden y luego repite. Cambia de esquina cuando llega al centro de la anterior.
2. **Elegir el próximo paso.** Ambos llaman a `Fantasma_ElegirPaso`. La búsqueda en anchura (BFS) guarda las casillas en una cola y examina cuatro vecinos por casilla. Descarta los muros, los límites del mapa y los vecinos ya descubiertos. Como cada paso cuesta una casilla, la primera ruta que alcanza la meta es de longitud mínima. En un empate cuenta el orden de exploración: arriba, abajo, izquierda y derecha.
3. **Ejemplo.** El rojo parte de (5, 7) y el jugador está en (7, 7). La búsqueda descubre (6, 7) y desde ahí llega a (7, 7). La respuesta es **(6, 7)**. El fantasma avanza hacia ese centro y allí vuelve a consultar el objetivo.
4. **Mover y detectar contacto.** El rojo recorre 2 casillas por segundo y el naranja 1.7. La distancia de cada cuadro depende de `dt`. La cara y los ojos giran hacia el vecino elegido. Si la distancia entre los centros del fantasma y del jugador cae dentro del radio de contacto, la partida termina y Enter permite reiniciar.

### Cómo se ve el haz detrás de una pared

`Juego_Dibujar`, en `src/juego.c`, coloca una lámina vertical sobre cada fantasma y la gira hacia la cámara. Su color identifica al fantasma y su posición horizontal indica dónde está en ese instante. El efecto se dibuja después de las paredes para aprovechar las distancias que OpenGL ya guardó.

| Pasada | Qué aparece en pantalla |
|---|---|
| 1 · Tramo visible | OpenGL dibuja las partes del haz que se ven directamente. El shader crea un centro brillante, bordes suaves y una punta que se desvanece. |
| 2 · Tramo oculto | OpenGL selecciona los fragmentos tapados por la escena. El shader descarta los que quedan por debajo de la altura 1.05 y dibuja el resto con menor intensidad. Así se puede ubicar al fantasma al otro lado del muro. |

Para ajustar **ancho, altura o posición**, busca `Haz de luz` en `juego.c`. Para ajustar **el núcleo, los bordes o la intensidad detrás de paredes**, busca `uHaz` en `src/shaders_fuente.c`. El color se suma al fondo según la transparencia de cada píxel. La iluminación de las paredes se calcula aparte.

## Qué otras funciones/técnicas se pudieron usar y por qué elegimos estas

Cada una también está explicada en el código, en los comentarios que empiezan
con `ALTERNATIVA`.

| Lo que usamos | Alternativa | Por qué preferimos lo nuestro |
|---|---|---|
| Matemáticas propias (`matematicas.c`) | **cglm** (GLM para C) | GLM es C++. cglm es muy buena, pero es otra dependencia; escribir `lookAt` y `perspective` a mano deja claro qué hace cada matriz. |
| **GLAD** | **GLEW** (`glewInit()`) | Es lo que usa el libro y solo incluye la versión que pedimos (3.3 core). |
| Callback de teclado + `teclasProcesadas` | `glfwGetKey()` dentro del ciclo | El callback detecta cuándo se *suelta* la tecla, así la C no cambia la cámara en cada cuadro. Es el mismo truco de Breakout. |
| Variable global `juego` | `glfwSetWindowUserPointer()` | Más sencillo de leer; Breakout hace lo mismo. |
| Shaders como texto dentro del código | Archivos `.vs/.fs` con un ResourceManager | Evita el error de "no encuentra el shader" según la carpeta desde donde se ejecuta. A cambio, hay que recompilar al cambiar un shader. |
| `glGetUniformLocation` en cada envío | Guardar las ubicaciones al inicio, o UBOs | Con tan pocos objetos no se nota la diferencia y el código queda más corto. |
| `mat3(modelo)` para las normales | `transpose(inverse(modelo))` | Solo usamos escalas iguales en los 3 ejes; la inversa sería trabajo extra en cada vértice. |
| Esfera generada a mano | Icoesfera, modelo `.obj` con Assimp, `glutSolidSphere` | Es la más fácil de entender. `glutSolidSphere`/`gluSphere` no existen en el perfil core 3.3. |
| Rotación solo en el eje Y | Rotación en cualquier eje (Rodrigues) o cuaterniones | PacMan solo gira sobre el piso. |
| Un dibujo por pared | **Instancing** (`glDrawArraysInstanced`) | Con ~100 paredes sobra rendimiento; instancing sería la mejora para mapas grandes. |
| Movimiento por casillas | Movimiento libre con colisión por eje | Cada giro ocurre en el centro del pasillo y sigue la dirección solicitada con las flechas. |
| Comer por distancia | Comer al entrar a la casilla | Por casilla la bolita desaparecería antes de llegar a ella. |
| Ángulos de Euler (yaw/pitch) | Cuaterniones | La cámara nunca rueda de lado, y así lo explica el libro. |
| Cámara de 3ª persona detrás de PacMan | Cámara desde arriba (como el original) | Se siente más 3D y deja ver la boca de PacMan. |
| Mapa escrito en el código | Leer niveles de archivos de texto (`GameLevel::Load`) | Con un solo nivel no hace falta depender de rutas de archivos. |
| Marcador en el título de la ventana | Texto con **FreeType** (capítulo Text Rendering) | FreeType necesita otra biblioteca y otro shader. |
| Niebla en el shader | `glFog` | `glFog` es de OpenGL antiguo y no existe en el perfil core. |

## Ideas para ampliar el proyecto
- Texturas en paredes y piso con `stb_image` (capítulo Textures).
- Sonido "waka waka" con irrKlang (como Breakout en "Audio").
- Partículas al comer una bolita grande (capítulo "Particles" de Breakout).
