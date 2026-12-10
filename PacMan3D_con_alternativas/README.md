# PacMan 3D en primera persona (C + OpenGL 3.3)

Un PacMan sin fantasmas: recorres un laberinto 3D y te comes todas las bolitas.
La cámara va en **primera persona**: ves cómo las bolitas vuelan hacia tu boca y
cómo las mandíbulas amarillas se cierran en cada mordida. Con la tecla **C**
cambias a **tercera persona** para ver a PacMan por fuera, con su boca animada.

Está basado en el juego **Breakout** del último capítulo de LearnOpenGL
("In Practice → 2D Game") y en los capítulos *Camera*, *Basic Lighting*,
*Light casters* y *Collision detection*.

## Controles

| Tecla | Acción |
|---|---|
| Mouse / ← → | Girar |
| W A S D / ↑ ↓ | Caminar |
| C | Cambiar entre 1ª y 3ª persona |
| Enter | Jugar otra vez (después de ganar) |
| Esc | Salir |

El marcador aparece en el título de la ventana. Bolita chica = 10 puntos,
bolita grande = 50.

## Archivos

| Archivo | Qué hace |
|---|---|
| `src/main.c` | Ventana, teclado, mouse y ciclo del juego |
| `src/juego.c/.h` | Mapa, movimiento, colisiones, comer bolitas y dibujo |
| `src/camara.c/.h` | Cámara en primera y tercera persona (yaw/pitch) |
| `src/shader.c/.h` | Compilar shaders y mandarles datos |
| `src/shaders_fuente.c/.h` | Código GLSL (iluminación Phong y mandíbulas) |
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
3. **Colisiones.** PacMan es un círculo y cada pared es una caja. Se usa la
   prueba círculo contra caja de Breakout, moviendo primero en X y luego en Z
   para resbalar por las paredes.
4. **Comer.** Cuando PacMan llega a una bolita, ésta vuela hacia la boca y se
   encoge mientras las mandíbulas se cierran; al terminar suma puntos.
5. **Mandíbulas.** En primera persona se dibuja encima de la escena un cuadrado
   de pantalla completa; el shader pinta dos curvas amarillas que se cierran.
6. **PacMan en tercera persona.** Es una esfera; el shader recorta una cuña
   para formar la boca y pinta de rojo oscuro el interior.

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
| Movimiento libre + colisión por eje | Empujar según la penetración (como la pelota de Breakout) o moverse de casilla en casilla (PacMan original) | Por eje es corto y no "tiembla" en esquinas; la cuadrícula se siente rígida en primera persona con mouse. |
| Comer por distancia | Comer al entrar a la casilla | Por casilla la bolita desaparecería antes de llegar a ella. |
| Ángulos de Euler (yaw/pitch) | Cuaterniones | La cámara nunca rueda de lado, y así lo explica el libro. |
| Cámara de 3ª persona detrás de PacMan | Cámara desde arriba (como el original) | Se siente más 3D y deja ver la boca de PacMan. |
| Mapa escrito en el código | Leer niveles de archivos de texto (`GameLevel::Load`) | Con un solo nivel no hace falta depender de rutas de archivos. |
| Marcador en el título de la ventana | Texto con **FreeType** (capítulo Text Rendering) | FreeType necesita otra biblioteca y otro shader. |
| Niebla en el shader | `glFog` | `glFog` es de OpenGL antiguo y no existe en el perfil core. |

## Ideas para ampliar el proyecto
- Fantasmas que persiguen a PacMan con búsqueda en anchura (BFS) sobre el mapa.
- Texturas en paredes y piso con `stb_image` (capítulo Textures).
- Sonido "waka waka" con irrKlang (como Breakout en "Audio").
- Partículas al comer una bolita grande (capítulo "Particles" de Breakout).
