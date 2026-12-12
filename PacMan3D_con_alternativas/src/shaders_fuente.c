/*
 * shaders_fuente.c
 * ---------------------------------------------------------------------------
 * Código GLSL de los shaders guardado como texto de C.
 *
 * En C, varios textos seguidos como "abc" "def" se juntan solos en "abcdef".
 * El "\n" al final de cada línea hace que, si hay un error en el shader,
 * el mensaje diga el número de línea correcto.
 * ---------------------------------------------------------------------------
 */
/*
 * ALTERNATIVA: el libro guarda cada shader en un archivo .vs / .fs y los lee
 * con un ResourceManager. Los dejamos dentro del código para que el programa
 * funcione sin importar desde qué carpeta se ejecute (un error muy común es
 * "no encuentra el archivo del shader" y la pantalla sale negra). La
 * desventaja es que si cambias un shader hay que volver a compilar.
 */
#include "shaders_fuente.h"

/* ============================ SHADER DE ESCENA ============================
 * Dibuja paredes, piso, bolitas y a PacMan (en tercera persona) con
 * iluminación Phong (capítulos "Basic Lighting" y "Light casters").       */

const char *VERTICE_ESCENA =
    "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"      /* posición del vértice   */
    "layout (location = 1) in vec3 aNormal;\n"   /* normal (hacia afuera)  */
    "uniform mat4 modelo;\n"
    "uniform mat4 vista;\n"
    "uniform mat4 proyeccion;\n"
    "out vec3 vPosMundo;\n"   /* posición en el mundo, para la luz         */
    "out vec3 vNormal;\n"
    "out vec3 vLocal;\n"      /* posición sin transformar, para la boca    */
    "void main() {\n"
    "    vec4 mundo = modelo * vec4(aPos, 1.0);\n"
    "    vPosMundo = mundo.xyz;\n"
    /* Como solo usamos escalas iguales en x, y, z, basta con mat3(modelo)
     * para girar la normal junto con el objeto.                           */
    "    vNormal = mat3(modelo) * aNormal;\n"
    "    vLocal = aPos;\n"
    "    gl_Position = proyeccion * vista * mundo;\n"
    "}\n";
/*
 * ALTERNATIVA: el libro usa transpose(inverse(modelo)) para las normales,
 * que es lo correcto cuando la escala NO es igual en los tres ejes. Aquí no
 * hace falta y nos ahorramos calcular una matriz inversa en cada vértice.
 */

const char *FRAGMENTO_ESCENA =
    "#version 330 core\n"
    "in vec3 vPosMundo;\n"
    "in vec3 vNormal;\n"
    "in vec3 vLocal;\n"
    "uniform vec3  uColor;\n"       /* color base del objeto               */
    "uniform vec3  uLuzPos;\n"      /* la luz viaja con PacMan             */
    "uniform vec3  uVistaPos;\n"    /* posición de la cámara               */
    "uniform float uEmision;\n"     /* mayor a 0 = el objeto brilla solo   */
    "uniform float uBoca;\n"        /* mayor a 0 = recortar boca de PacMan */
    "uniform float uHaz;\n"         /* 0 = objeto normal, 1 = haz visible, 2 = haz oculto. */
    "uniform float uFantasma;\n"    /* Menos niebla para distinguir los fantasmas a distancia. */
    "uniform vec3  uColorNiebla;\n"
    "out vec4 FragColor;\n"
    "void main() {\n"
    /* Estas cadenas son el programa GLSL que la GPU ejecuta para cada píxel.
     * En la pasada oculta, y=1.05 deja un pequeño margen sobre la pared de
     * altura 1. Solo la parte superior revela la dirección del fantasma.
     * Descartar las caras traseras evita sumar su brillo por segunda vez. */
    "    if (uHaz > 0.5) {\n"
    "        if (!gl_FrontFacing || (uHaz > 1.5 && vPosMundo.y < 1.05)) discard;\n"
    /* En el cubo, x local va de -0.5 a 0.5. borde vale 0 en el centro y 1
     * en los extremos. El halo pierde intensidad hacia los lados. El núcleo,
     * más estrecho, mezcla un poco de blanco con el rojo o el naranja. */
    "        float borde = abs(vLocal.x) * 2.0;\n"
    "        float halo = exp(-3.8 * borde * borde) * (1.0 - smoothstep(0.75, 1.0, borde));\n"
    "        float nucleo = exp(-28.0 * borde * borde);\n"
    /* altura desvanece la punta. fuerza atenúa la sección oculta al 60 %.
     * El último componente de FragColor pondera la suma de luz al fondo. */
    "        float altura = 1.0 - smoothstep(0.10, 0.50, vLocal.y);\n"
    "        float fuerza = (uHaz > 1.5) ? 0.60 : 1.0;\n"
    "        FragColor = vec4(mix(uColor, vec3(1.0), 0.28 * nucleo), halo * altura * fuerza);\n"
    "        return;\n"
    "    }\n"
    /* Boca de PacMan: descartamos (no dibujamos) los píxeles que caen
     * dentro de una "cuña" que mira hacia +X en la esfera.                */
    "    if (uBoca > 0.0 && vLocal.x > 0.0) {\n"
    "        float ang = atan(vLocal.y, vLocal.x);\n"
    "        if (abs(ang) < uBoca) discard;\n"
    "    }\n"
    "    vec3 N = normalize(vNormal);\n"
    "    vec3 base = uColor;\n"
    /* Si vemos la cara de atrás de PacMan (su interior, por la boca),
     * la pintamos rojo oscuro y volteamos la normal.                      */
    "    if (uBoca > 0.0 && !gl_FrontFacing) {\n"
    "        N = -N;\n"
    "        base = vec3(0.35, 0.05, 0.05);\n"
    "    }\n"
    "    vec3 L = uLuzPos - vPosMundo;\n"
    "    float d = length(L);\n"
    "    L = L / d;\n"
    "    vec3 V = normalize(uVistaPos - vPosMundo);\n"
    "    vec3 R = reflect(-L, N);\n"
    /* Atenuación: la luz se debilita con la distancia (valores de la
     * tabla del capítulo "Light casters" para un alcance de 50).          */
    "    float aten = 1.0 / (1.0 + 0.09 * d + 0.032 * d * d);\n"
    "    float ambiente  = 0.18;\n"
    "    float difusa    = max(dot(N, L), 0.0);\n"
    "    float especular = pow(max(dot(V, R), 0.0), 32.0) * 0.35;\n"
    "    vec3 color = base * (ambiente + difusa * aten) + vec3(especular * aten)\n"
    "               + base * uEmision;\n"
    /* Niebla: lo lejano se mezcla con el color del fondo y el laberinto
     * se ve más profundo.                                                 */
    "    float dist = length(uVistaPos - vPosMundo);\n"
    "    float niebla = clamp((dist - 3.0) / 12.0, 0.0, 1.0);\n"
    "    FragColor = vec4(mix(color, uColorNiebla, niebla * (1.0 - 0.94 * uFantasma)), 1.0);\n"
    "}\n";
/*
 * ALTERNATIVA: en OpenGL antiguo existía glFog() para la niebla, pero es
 * del pipeline fijo y no existe en el perfil "core" 3.3 que usa el libro,
 * por eso la calculamos en el shader.
 */

/* ============================ SHADER DE BOCA ==============================
 * Se usa en primera persona: dibuja las "mandíbulas" amarillas de PacMan
 * arriba y abajo de la pantalla. Se cierran cuando come una bolita, así se
 * ve la mordida desde adentro. Usa un cuadrado que cubre toda la pantalla
 * (coordenadas de -1 a 1), como el de post-procesamiento de Breakout.     */

const char *VERTICE_BOCA =
    "#version 330 core\n"
    "layout (location = 0) in vec2 aPos;\n"
    "out vec2 vPos;\n"
    "void main() {\n"
    "    vPos = aPos;\n"
    "    gl_Position = vec4(aPos, 0.0, 1.0);\n"
    "}\n";

const char *FRAGMENTO_BOCA =
    "#version 330 core\n"
    "in vec2 vPos;\n"
    "uniform float uCierre;\n"   /* 0 = boca abierta, 1 = cerrada          */
    "out vec4 FragColor;\n"
    "void main() {\n"
    /* El borde de cada mandíbula es una curva (parábola) que baja desde
     * arriba (o sube desde abajo) según uCierre. Con abs(y) una sola
     * fórmula sirve para las dos mandíbulas, porque son simétricas.       */
    "    float borde = mix(1.2, 0.0, uCierre) + 0.25 * vPos.x * vPos.x;\n"
    "    float d = abs(vPos.y) - borde;\n"
    "    if (d < 0.0) discard;\n"
    "    vec3 amarillo = vec3(1.0, 0.85, 0.0);\n"
    /* Más claro en el labio y más oscuro hacia adentro, para dar volumen. */
    "    vec3 color = mix(amarillo * 1.1, amarillo * 0.4, smoothstep(0.0, 0.5, d));\n"
    "    FragColor = vec4(color, 0.93);\n"
    "}\n";
