/*
 * juego.c
 * ---------------------------------------------------------------------------
 * Lógica y dibujo del juego. Es el equivalente a game.cpp del juego
 * Breakout del libro, pero en 3D y con un laberinto tipo PacMan.
 * ---------------------------------------------------------------------------
 */
#include <glad/glad.h>
#include <GLFW/glfw3.h>    /* solo para los códigos de las teclas */
#include <string.h>
#include <math.h>
#include "juego.h"
#include "fantasma.h"
#include "shader.h"
#include "shaders_fuente.h"

/* ----------------------------- Constantes -------------------------------- */

#define ALTURA_OJOS       0.35f   /* altura de la cámara en primera persona */
#define RADIO_BOLITA      0.07f
#define RADIO_BOLITA_GDE  0.16f
#define DURACION_MORDIDA  0.30f   /* segundos que tarda una mordida         */
#define VEL_GIRO_TECLADO  120.0f  /* grados por segundo al girar con flechas */

/*
 * El nivel. Cada carácter es una casilla de 1 x 1 en el mundo:
 * la casilla de la fila f y la columna c tiene su centro en x = c, z = f.
 * Si cambias el mapa, actualiza FILAS_NIVEL_1 con el número de renglones.
 */
#define FILAS_NIVEL_1 15
const char *NIVEL_1[FILAS_NIVEL_1] = {
    "###############",
    "#o...........o#",
    "#.#####.#####.#",
    "#.....#.#.....#",
    "###.#.#.#.#.###",
    "#...#.... #...#",
    "#.#####.#####.#",
    "#......P......#",
    "#.#####.#####.#",
    "#...#.....#...#",
    "###.#.#.#.#.###",
    "#.....#.#.....#",
    "#.#####.#####.#",
    "#o...........o#",
    "###############"
};
/*
 * ALTERNATIVA: el libro carga los niveles de Breakout desde archivos de
 * texto (GameLevel::Load). Con un solo nivel lo dejamos aquí para no depender
 * de rutas de archivos; para varios niveles convendría leerlos con fopen() y
 * fgets().
 */

/* =========================================================================
 *                         INICIO Y CARGA DEL NIVEL
 * ========================================================================= */

void Juego_Iniciar(Juego *j, int ancho, int alto)
{
    int i;

    j->ancho = ancho;
    j->alto = alto;

    /* Ninguna tecla empieza presionada. */
    for (i = 0; i < MAX_TECLAS; i++) {
        j->teclas[i] = 0;
        j->teclasProcesadas[i] = 0;
    }

    /* 1) Compilar los dos programas de shaders. */
    j->shaderEscena = Shader_Compilar(VERTICE_ESCENA, FRAGMENTO_ESCENA);
    j->shaderBoca   = Shader_Compilar(VERTICE_BOCA, FRAGMENTO_BOCA);

    /* 2) Crear las figuras una sola vez. Todas las paredes usan el mismo
     *    cubo y todas las bolitas la misma esfera; lo único que cambia es
     *    la matriz "modelo" con la que se dibujan. */
    j->cubo   = Malla_CrearCubo();
    j->esfera = Malla_CrearEsfera(24, 16);
    j->cuadro = Malla_CrearCuadroPantalla();

    /* 3) La cámara empieza en primera persona. yaw = -90° hace que mire
     *    hacia -Z, o sea "hacia arriba" del mapa (igual que en el libro). */
    Camara_Iniciar(&j->camara, -90.0f);

    /* 4) Leer el mapa y colocar a PacMan y las bolitas. */
    Juego_CargarNivel(j);
}

void Juego_CargarNivel(Juego *j)
{
    int f, c;
    char ch;
    Bolita *b;

    j->filas = FILAS_NIVEL_1;
    j->cols = (int)strlen(NIVEL_1[0]);    /* largo del primer renglón */
    j->numBolitas = 0;
    j->puntos = 0;
    j->tiempo = 0.0f;
    j->cierreBoca = 0.0f;
    j->temporizadorMordida = 0.0f;
    j->estado = JUEGO_ACTIVO;
    Fantasmas_Iniciar(j);

    /* Valores iniciales del jugador */
    j->jugador.radio = 0.25f;     /* menor a 0.5 para caber en los pasillos */
    j->jugador.velocidad = 2.5f;  /* mismo valor que la cámara del libro    */
    j->jugador.moviendose = 0;
    j->jugador.df=0;
    j->jugador.dc=0;
    j->jugador.dfSolicitada=0;
    j->jugador.dcSolicitada=0;


    /* Recorremos el mapa casilla por casilla. */
    for (f = 0; f < j->filas; f++) {
        strcpy(j->mapa[f], NIVEL_1[f]);
        for (c = 0; c < j->cols; c++) {
            ch = j->mapa[f][c];
            if (ch == '.' || ch == 'o') {
                /* Agregar una bolita al final del arreglo. */
                b = &j->bolitas[j->numBolitas];
                b->x = (float)c;
                b->z = (float)f;
                b->estado = BOLITA_VIVA;
                b->t = 0.0f;
                if (ch == 'o') {
                    b->grande = 1;
                } else {
                    b->grande = 0;
                }
                j->numBolitas = j->numBolitas + 1;
            } else if (ch == 'P') {
                j->jugador.x = (float)c;
                j->jugador.z = (float)f;
                j->jugador.filaDestino = f;  /* f es la fila donde encontramos la P. */
                j->jugador.colDestino = c;   /* c es la columna donde encontramos la P. */
                j->jugador.distanciaPendiente = 0.0f;  /* PacMan empieza en el centro de la casilla P. */
            }
        }
    }
    j->bolitasRestantes = j->numBolitas;

    /* Volver a mirar hacia el inicio (se conserva el modo de cámara). */
    j->camara.yaw = -90.0f;
    j->camara.pitch = 0.0f;
    Camara_ActualizarVectores(&j->camara);

    j->tituloPendiente = 1;
}

/* =========================================================================
 *                               COLISIONES
 * ========================================================================= */

/* Regresa 1 si la casilla (f, c) es pared. Fuera del mapa cuenta como pared. */
int hayMuroEnMapa(const Juego *j, int f, int c)
{
    if (f < 0 || c < 0 || f >= j->filas || c >= j->cols) {
        return 1;
    }
    if (j->mapa[f][c] == '#') {
        return 1;
    }
    return 0;
}


/* En el centro de la casilla, acepta el giro solicitado si el vecino es transitable. */
static void elegirDireccion(Juego *j)
{
    Jugador *p = &j->jugador;  /* p nos permite escribir menos al usar los datos de PacMan. */

    /* Si todavía no se ha pulsado una flecha, conservamos la dirección actual. */
    if (p->dfSolicitada == 0 && p->dcSolicitada == 0) {
        return;
    }

    /* Calculamos qué casilla queda en la dirección de la flecha. */
    int fila = p->filaDestino + p->dfSolicitada;
    int col = p->colDestino + p->dcSolicitada;

    /* Si hay paso, PacMan adopta la dirección solicitada. */
    if (hayMuroEnMapa(j, fila, col) == 0) {
        p->df = p->dfSolicitada;
        p->dc = p->dcSolicitada;
    }
}

/* Reserva el siguiente centro y la distancia que el jugador debe recorrer para llegar. */
static void elegirDestino(Juego *j)
{
    Jugador *p = &j->jugador;  /* p apunta a los datos de PacMan. */

    /* Si aún va camino a una casilla, primero tiene que llegar. */
    if (p->distanciaPendiente > 0.0f) {
        return;
    }

    /* Ya está en el centro. Aquí puede aceptar el giro que pediste. */
    elegirDireccion(j);

    /* Si sigue quieto, todavía no hay un destino nuevo. */
    if (p->df == 0 && p->dc == 0) {
        return;
    }

    /* Miramos la casilla que queda delante de PacMan. */
    int fila = p->filaDestino + p->df;
    int col = p->colDestino + p->dc;

    if (hayMuroEnMapa(j, fila, col)) {
        return;  /* Hay pared. PacMan se queda en el centro. */
    }

    /* Hay paso. Guardamos el destino, a una casilla de distancia. */
    p->filaDestino = fila;
    p->colDestino = col;
    p->distanciaPendiente = 1.0f;

    }


/* Acerca la vista a la dirección real de marcha por el giro más corto. */
static void girarCamara(Juego *j, float dt)
{
    Jugador *p = &j->jugador;
    float objetivo;

    /* Elegimos hacia dónde debe mirar la cámara. */
    if (p->dc == 1) {
        objetivo = 0.0f;      /* Derecha del mapa. */
    } else if (p->dc == -1) {
        objetivo = 180.0f;    /* Izquierda del mapa. */
    } else if (p->df == 1) {
        objetivo = 90.0f;     /* Abajo del mapa. */
    } else if (p->df == -1) {
        objetivo = -90.0f;    /* Arriba del mapa. */
    } else {
        return;               /* PacMan todavía está quieto al inicio. */
    }

    /* Calculamos cuánto falta para mirar hacia el objetivo. */
    float diferencia = objetivo - j->camara.yaw;

    /* Elegimos el camino corto para girar. */
    while (diferencia > 180.0f) {
        diferencia -= 360.0f;
    }
    while (diferencia < -180.0f) {
        diferencia += 360.0f;
    }

    /* Limitamos cuánto puede girar la cámara en este cuadro. */
    float paso = 270.0f * dt;

    if (diferencia > paso) {
        j->camara.yaw += paso;
    } else if (diferencia < -paso) {
        j->camara.yaw -= paso;
    } else {
        j->camara.yaw = objetivo;  /* Solo faltaba un paso pequeño. */
    }

    Camara_ActualizarVectores(&j->camara);
}


/* Avanza por un eje y limita el paso para detenerse exactamente en el centro. */
static void moverPorCasillas(Juego *j, float dt)
{
    Jugador *p = &j->jugador;  /* p apunta a los datos de PacMan. */

    /* Si ya llegó al centro, busca la siguiente casilla. */
    elegirDestino(j);

    /* Si está quieto o hay pared, aquí termina el movimiento. */
    if (p->distanciaPendiente == 0.0f) {
        p->moviendose = 0;
        return;
    }

    /* Calculamos cuánto puede avanzar durante este cuadro. */
    float paso = p->velocidad * dt;

    /* Si le falta muy poco, avanza solo lo necesario para llegar. */
    if (paso > p->distanciaPendiente) {
        paso = p->distanciaPendiente;
    }

    p->distanciaPendiente -= paso;  /* Restamos lo que acaba de avanzar. */

    /* La columna corresponde a x y la fila corresponde a z. */
    p->x = p->colDestino - p->dc * p->distanciaPendiente;
    p->z = p->filaDestino - p->df * p->distanciaPendiente;

    p->moviendose = 1;
}

/*
 * ¿Un círculo con centro (x, z) y radio r toca alguna pared?
 *
 * Es la prueba "círculo contra caja (AABB)" del capítulo "Collision
 * detection" del juego Breakout (la que usa la pelota con los ladrillos):
 *   1. Buscamos el punto de la caja más cercano al centro del círculo,
 *      limitando (clamp) el centro a los bordes de la caja.
 *   2. Si ese punto está a menos de r del centro, hay choque.
 *
 * Solo revisamos las 9 casillas alrededor del jugador: una pared más lejana
 * no la puede tocar.
 */
int chocaConPared(Juego *j, float x, float z, float r)
{
    int fc = (int)floorf(z + 0.5f);   /* casilla donde está el centro */
    int cc = (int)floorf(x + 0.5f);
    int f, c;
    float px, pz, dx, dz;

    for (f = fc - 1; f <= fc + 1; f++) {
        for (c = cc - 1; c <= cc + 1; c++) {
            if (hayMuroEnMapa(j, f, c)) {
                /* La pared (f, c) es una caja de c-0.5 a c+0.5 en x
                 * y de f-0.5 a f+0.5 en z. */
                px = limitar(x, c - 0.5f, c + 0.5f);
                pz = limitar(z, f - 0.5f, f + 0.5f);
                dx = x - px;
                dz = z - pz;
                /* Comparamos distancias al cuadrado para no sacar raíz. */
                if (dx * dx + dz * dz < r * r) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/*
 * Mueve al jugador, pero primero en X y luego en Z por separado.
 * Si moverse en X choca, solo se cancela X y se conserva Z. Así PacMan
 * se "resbala" a lo largo de la pared en vez de quedarse pegado cuando
 * choca en diagonal.
 */
/*
 * ALTERNATIVA 1 (la del libro con la pelota): moverse y, si hay choque,
 * empujar el objeto hacia afuera según qué tanto se metió en la pared. Es
 * más precisa, pero más larga y puede "temblar" en las esquinas.
 * ALTERNATIVA 2 (la del PacMan original): moverse de casilla en casilla en
 * una cuadrícula. Es muy simple, pero en primera persona con mouse se siente
 * rígido; el movimiento libre se siente más natural.
 */
void moverConColision(Juego *j, float dx, float dz)
{
    Jugador *p = &j->jugador;

    if (chocaConPared(j, p->x + dx, p->z, p->radio) == 0) {
        p->x = p->x + dx;
    }
    if (chocaConPared(j, p->x, p->z + dz, p->radio) == 0) {
        p->z = p->z + dz;
    }
}

/* =========================================================================
 *                             ENTRADA (TECLADO)
 * ========================================================================= */

void Juego_ProcesarEntrada(Juego *j, float dt)
{
    /* C cambia la cámara una sola vez por pulsación. */
    if (j->teclas[GLFW_KEY_C] == 1 && j->teclasProcesadas[GLFW_KEY_C] == 0) {
        Camara_CambiarModo(&j->camara);
        j->teclasProcesadas[GLFW_KEY_C] = 1;
        j->tituloPendiente = 1;
    }

    /* Al ganar o perder, Enter vuelve a cargar el nivel y reinicia ambos fantasmas. */
    if (j->estado != JUEGO_ACTIVO) {
        j->jugador.moviendose = 0;

        if (j->teclas[GLFW_KEY_ENTER] == 1 && j->teclasProcesadas[GLFW_KEY_ENTER] == 0) {
            j->teclasProcesadas[GLFW_KEY_ENTER] = 1;
            Juego_CargarNivel(j);
        }

        return;  /* Termina este cuadro sin mover a PacMan. */
    }

    /* Durante la partida, avanza por el centro del pasillo. */
    moverPorCasillas(j, dt);
    girarCamara(j, dt);
}

/* =========================================================================
 *                       ACTUALIZAR (LÓGICA DEL JUEGO)
 * ========================================================================= */

void Juego_Actualizar(Juego *j, float dt)
{
    int i;
    Bolita *b;
    float dx, dz;
    float abreCierra, mordida, progreso;

    j->tiempo = j->tiempo + dt;
    Fantasmas_Actualizar(j, dt);
    if (j->estado == JUEGO_PERDIDO)
        return;

    for (i = 0; i < j->numBolitas; i++) {
        b = &j->bolitas[i];

        if (b->estado == BOLITA_VIVA && j->estado == JUEGO_ACTIVO) {
            /* ¿PacMan está encima de la bolita? Si la distancia entre los
             * centros es menor que el radio de PacMan, se la come. */
            dx = j->jugador.x - b->x;
            dz = j->jugador.z - b->z;
            if (dx * dx + dz * dz < j->jugador.radio * j->jugador.radio) {
                b->estado = BOLITA_COMIENDOSE;   /* empieza la animación */
                b->t = 0.0f;
                j->temporizadorMordida = DURACION_MORDIDA;
            }
        } else if (b->estado == BOLITA_COMIENDOSE) {
            b->t = b->t + dt;
            if (b->t >= DURACION_MORDIDA) {      /* terminó la mordida */
                b->estado = BOLITA_COMIDA;
                /* Puntos como en el original: 10 la chica, 50 la grande. */
                if (b->grande == 1) {
                    j->puntos = j->puntos + 50;
                } else {
                    j->puntos = j->puntos + 10;
                }
                j->bolitasRestantes = j->bolitasRestantes - 1;
                j->tituloPendiente = 1;
            }
        }
    }
    /*
     * ALTERNATIVA: revisar si PacMan y la bolita están en la misma casilla
     * del mapa. Es más barato, pero la bolita desaparecería en cuanto entras
     * a la casilla, antes de llegar a ella, y en primera persona se nota.
     */

    /* --- Animación de la boca ("waka waka") ---
     * Al caminar, la boca se abre y cierra un poco con una onda seno.
     * Al morder se cierra por completo: sin(pi * progreso) va de 0 a 1 y
     * regresa a 0. */
    if (j->jugador.moviendose == 1) {
        abreCierra = 0.18f + 0.25f * (0.5f + 0.5f * sinf(j->tiempo * 14.0f));
    } else {
        abreCierra = 0.18f;    /* en reposo se asoma un poquito el labio */
    }

    mordida = 0.0f;
    if (j->temporizadorMordida > 0.0f) {
        j->temporizadorMordida = j->temporizadorMordida - dt;
        progreso = 1.0f - j->temporizadorMordida / DURACION_MORDIDA;
        progreso = limitar(progreso, 0.0f, 1.0f);
        mordida = sinf(PI_F * progreso);
    }
    j->cierreBoca = mayor(abreCierra, mordida);

    /* ¿Ya no quedan bolitas? ¡Ganaste! */
    if (j->estado == JUEGO_ACTIVO && j->bolitasRestantes == 0) {
        j->estado = JUEGO_GANADO;
        j->tituloPendiente = 1;
    }
}

/* =========================================================================
 *                                  DIBUJO
 * ========================================================================= */

/* Dibuja una malla con su matriz modelo, color, brillo y boca. */
void dibujarObjeto(Juego *j, Malla *m, Mat4 modelo, Vec3 color, float emision, float boca)
{
    Shader_SetMat4(j->shaderEscena, "modelo", &modelo);
    Shader_SetVec3(j->shaderEscena, "uColor", color);
    Shader_SetFloat(j->shaderEscena, "uEmision", emision);
    Shader_SetFloat(j->shaderEscena, "uBoca", boca);
    Malla_Dibujar(m);
}

void Juego_Dibujar(Juego *j)
{
    Vec3 posJugador, centro, puntoBoca, pos;
    Mat4 vista, proy, modelo, rotacion, escala;
    float aspecto, radio, y, brillo, p, r, boca;
    int f, c, i;
    Bolita *b;

    posJugador = v3(j->jugador.x, 0.0f, j->jugador.z);

    /* --- 1) Matriz de vista (cámara) y de proyección --- */
    vista = Camara_Seguir(&j->camara, posJugador, ALTURA_OJOS);

    aspecto = 1.0f;
    if (j->alto > 0) {
        aspecto = (float)j->ancho / (float)j->alto;
    }
    /* Plano cercano de 0.05: las bolitas que se acercan a la boca se ven
     * hasta muy cerca sin cortarse. */
    proy = m4_perspectiva(radianes(70.0f), aspecto, 0.05f, 100.0f);

    Shader_Usar(j->shaderEscena);
    Shader_SetMat4(j->shaderEscena, "vista", &vista);
    Shader_SetMat4(j->shaderEscena, "proyeccion", &proy);
    Shader_SetVec3(j->shaderEscena, "uVistaPos", j->camara.posicion);
    /* La luz va encima de PacMan, como si llevara una lámpara. */
    Shader_SetVec3(j->shaderEscena, "uLuzPos", v3(j->jugador.x, 0.9f, j->jugador.z));
    /* Mismo color que el fondo (glClearColor en main.c). */
    Shader_SetVec3(j->shaderEscena, "uColorNiebla", v3(0.01f, 0.01f, 0.03f));

    /* --- 2) Piso: un cubo muy aplanado debajo de todo el laberinto --- */
    centro = v3((j->cols - 1) * 0.5f, -0.01f, (j->filas - 1) * 0.5f);
    modelo = m4_multiplicar(m4_trasladar(centro),
                            m4_escalar(v3((float)j->cols, 0.02f, (float)j->filas)));
    dibujarObjeto(j, &j->cubo, modelo, v3(0.06f, 0.06f, 0.14f), 0.0f, 0.0f);

    /* --- 3) Paredes: un cubo de 1 x 1 x 1 en cada '#' --- */
    for (f = 0; f < j->filas; f++) {
        for (c = 0; c < j->cols; c++) {
            if (j->mapa[f][c] == '#') {
                modelo = m4_trasladar(v3((float)c, 0.5f, (float)f));
                dibujarObjeto(j, &j->cubo, modelo, v3(0.10f, 0.20f, 0.95f), 0.05f, 0.0f);
            }
        }
    }
    /*
     * ALTERNATIVA: "instancing" (capítulo "Instancing", con
     * glDrawArraysInstanced) dibujaría todas las paredes en una sola llamada.
     * Con unas 100 paredes el ciclo normal es suficientemente rápido y más
     * fácil de seguir.
     */

    /* --- 4) Fantasmas --- */
    Shader_SetFloat(j->shaderEscena, "uFantasma", 1.0f);
    for (i = 0; i < NUM_FANTASMAS; i++) {
        Fantasma *g = &j->fantasmas[i];
        Vec3 color = v3(1.0f, 0.05f, 0.05f);
        if (i == NARANJA)
            color = v3(1.0f, 0.39f, 0.025f);

        Mat4 base = m4_multiplicar(m4_trasladar(v3(g->x, 0, g->z)), m4_rotarY(g->angulo));
        pos = v3(0, 0.40f, 0);                     /* Posición del cuerpo respecto del fantasma. */
        escala = m4_escalar(v3(0.27f, 0.24f, 0.22f));
        modelo = m4_multiplicar(base, m4_multiplicar(m4_trasladar(pos), escala));
        dibujarObjeto(j, &j->esfera, modelo, color, 1.55f, 0.0f);

        for (int lado = -1; lado <= 1; lado += 2) {
            float xOjo = lado * 0.085f;
            pos = v3(xOjo, 0.46f, 0.19f);          /* Blanco del ojo. */
            escala = m4_escalar(v3(0.065f, 0.080f, 0.045f));
            modelo = m4_multiplicar(base, m4_multiplicar(m4_trasladar(pos), escala));
            dibujarObjeto(j, &j->esfera, modelo, v3(1, 1, 1), 0.7f, 0.0f);

            pos = v3(xOjo, 0.46f, 0.23f);          /* Pupila centrada hacia el frente. */
            escala = m4_escalar(v3(0.031f, 0.042f, 0.018f));
            modelo = m4_multiplicar(base, m4_multiplicar(m4_trasladar(pos), escala));
            dibujarObjeto(j, &j->esfera, modelo, v3(0.04f, 0.10f, 0.30f), 0.1f, 0.0f);
        }
    }

    Shader_SetFloat(j->shaderEscena, "uFantasma", 0.0f);

    /* --- 5) Bolitas --- */
    /* "puntoBoca" es a donde vuela la bolita cuando te la comes. En primera
     * persona está justo enfrente de la cámara; en tercera persona, en la
     * boca de la esfera de PacMan. */
    if (j->camara.modo == CAM_PRIMERA_PERSONA) {
        puntoBoca = v3_suma(j->camara.posicion, v3_escala(j->camara.frente, 0.12f));
        puntoBoca = v3_suma(puntoBoca, v3(0.0f, -0.04f, 0.0f));
    } else {
        puntoBoca = v3(j->jugador.x, ALTURA_OJOS, j->jugador.z);
        puntoBoca = v3_suma(puntoBoca, v3_escala(Camara_FrentePlano(&j->camara), j->jugador.radio * 0.5f));
    }

    for (i = 0; i < j->numBolitas; i++) {
        b = &j->bolitas[i];
        if (b->estado == BOLITA_COMIDA) {
            continue;   /* ya no existe: pasamos a la siguiente */
        }

        /* Tamaño y brillo: las grandes parpadean, como en el original. */
        if (b->grande == 1) {
            radio = RADIO_BOLITA_GDE;
            brillo = 0.6f + 0.4f * sinf(j->tiempo * 6.0f);
        } else {
            radio = RADIO_BOLITA;
            brillo = 0.6f;
        }

        /* Flotan un poco arriba y abajo; sumar (x + z) hace que no suban
         * todas al mismo tiempo. */
        y = ALTURA_OJOS + 0.04f * sinf(j->tiempo * 3.0f + b->x + b->z);
        pos = v3(b->x, y, b->z);

        if (b->estado == BOLITA_COMIENDOSE) {
            /* En la primera mitad de la mordida la bolita vuela hacia la
             * boca y se encoge; en la segunda mitad ya está "adentro". */
            p = b->t / (DURACION_MORDIDA * 0.5f);
            if (p >= 1.0f) {
                continue;
            }
            pos = v3_mezclar(pos, puntoBoca, p);
            radio = radio * (1.0f - 0.7f * p);
        }

        modelo = m4_multiplicar(m4_trasladar(pos), m4_escalar(v3(radio, radio, radio)));
        dibujarObjeto(j, &j->esfera, modelo, v3(1.0f, 0.80f, 0.70f), brillo, 0.0f);
    }

    /* --- 6) PacMan (solo en tercera persona; en primera estamos dentro) --- */
    if (j->camara.modo == CAM_TERCERA_PERSONA) {
        r = j->jugador.radio;
        /* Orden: escalar -> girar hacia donde mira -> llevar a su lugar.
         * Usamos -yaw porque m4_rotarY gira al revés que el yaw. */
        escala   = m4_escalar(v3(r, r, r));
        rotacion = m4_rotarY(-radianes(j->camara.yaw));
        modelo   = m4_trasladar(v3(j->jugador.x, ALTURA_OJOS, j->jugador.z));
        modelo   = m4_multiplicar(modelo, m4_multiplicar(rotacion, escala));
        /* Apertura de la boca en radianes: abierta ~0.8, cerrada ~0. */
        boca = 0.8f * (1.0f - j->cierreBoca) + 0.001f;
        dibujarObjeto(j, &j->esfera, modelo, v3(1.0f, 0.85f, 0.0f), 0.1f, boca);
    }

    /* --- 7) Haz de luz sobre cada fantasma ---
     * El piso, las paredes y los personajes ya dejaron sus distancias en el
     * búfer de profundidad. Usamos esos datos para dibujar el mismo haz dos
     * veces: primero su parte visible y después su parte alta si quedó tapada.
     * El shader calcula el brillo de cada píxel en shaders_fuente.c. */
    glDepthMask(GL_FALSE);                         /* Consulta las distancias sin escribir encima de ellas. */
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);             /* Suma al fondo el color del haz según su transparencia. */
    for (int i = 0; i < NUM_FANTASMAS; i++) {
        Fantasma *g = &j->fantasmas[i];
        Vec3 colorHaz = v3(1.0f, 0.045f, 0.08f);
        if (i == NARANJA)
            colorHaz = v3(1.0f, 0.45f, 0.035f);

        /* El haz es un cubo muy delgado. Lo giramos hacia la cámara para
         * que conserve su ancho aparente al rodearlo. Sigue al fantasma en X y Z. */
        float giro = atan2f(j->camara.posicion.x - g->x, j->camara.posicion.z - g->z);
        Mat4 base = m4_trasladar(v3(g->x, 3.125f, g->z));
        escala = m4_escalar(v3(0.56f, 5.0f, 0.008f));  /* Alto 5: desde y=0.625 hasta y=5.625. */
        modelo = m4_multiplicar(base, m4_multiplicar(m4_rotarY(giro), escala));

        Shader_SetFloat(j->shaderEscena, "uHaz", 1.0f);  /* Primera pasada: luz delante de la geometría. */
        dibujarObjeto(j, &j->cubo, modelo, colorHaz, 0, 0);
        glDepthFunc(GL_GREATER);                    /* Segunda pasada: selecciona los píxeles tapados. */
        Shader_SetFloat(j->shaderEscena, "uHaz", 2.0f);
        dibujarObjeto(j, &j->cubo, modelo, colorHaz, 0, 0);
        glDepthFunc(GL_LESS);
    }
    /* Restauramos el dibujo normal para las mandíbulas y el siguiente cuadro. */
    Shader_SetFloat(j->shaderEscena, "uHaz", 0.0f);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_TRUE);

    /* --- 8) Mandíbulas en primera persona (dibujo 2D encima de todo) ---
     * Apagamos la prueba de profundidad para que nada las tape, y el
     * blending (activado en main.c) las hace un poco transparentes. */
    if (j->camara.modo == CAM_PRIMERA_PERSONA) {
        glDisable(GL_DEPTH_TEST);
        Shader_Usar(j->shaderBoca);
        Shader_SetFloat(j->shaderBoca, "uCierre", j->cierreBoca);
        Malla_Dibujar(&j->cuadro);
        glEnable(GL_DEPTH_TEST);
    }
}

/* Libera todo lo que se creó en la tarjeta de video. */
void Juego_Liberar(Juego *j)
{
    Malla_Liberar(&j->cubo);
    Malla_Liberar(&j->esfera);
    Malla_Liberar(&j->cuadro);
    glDeleteProgram(j->shaderEscena);
    glDeleteProgram(j->shaderBoca);
}
