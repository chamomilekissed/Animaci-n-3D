/*
 * fantasma.c
 * ---------------------------------------------------------------------------
 * El fantasma rojo persigue la casilla de PacMan. El naranja recorre las
 * cuatro esquinas del laberinto. Ambos usan búsqueda en anchura (BFS) para
 * elegir el siguiente paso al llegar al centro de una casilla. Entre centros
 * avanzan según su velocidad y el tiempo del cuadro. Juego_Dibujar, en
 * juego.c, usa su posición para dibujar el cuerpo, los ojos y el haz de luz.
 * ---------------------------------------------------------------------------
 */
#include "fantasma.h"
#include <math.h>

typedef struct {
    int fila, columna;                             /* Ubicación en el mapa: fila en Z, columna en X. */
} Casilla;

typedef struct {
    Casilla casillas[MAX_FILAS * MAX_COLS];        /* Hay espacio para visitar el mapa completo. */
    int inicio, fin;                               /* Próximo sitio de lectura y de escritura. */
} Cola;

static const Casilla movimientos[4] = {
    {-1, 0}, {1, 0}, {0, -1}, {0, 1}               /* Arriba, abajo, izquierda y derecha. */
};

/* Búsqueda en anchura (BFS). Los pares siempre están en orden (fila, columna).
 * La cola saca primero la casilla que entró primero. Así se revisan las que
 * están a un paso, después a dos, etc. Como todos los pasos cuestan una casilla,
 * la primera ruta que alcanza el objetivo tiene el menor número de pasos.
 * filaJugador y colJugador reciben el objetivo: el rojo usa la posición de
 * PacMan y el naranja usa la esquina que le toca visitar.
 * Devuelve 1 y escribe el vecino por el que hay que salir. Devuelve 0 y deja
 * la posición de origen si ya llegó, algún extremo es muro o no hay camino. */
int Fantasma_ElegirPaso(const Juego *j, int filaFantasma, int colFantasma,
                        int filaJugador, int colJugador, int *filaSiguiente, int *colSiguiente)
{
    Cola pendientes = {0};
    int visitada[MAX_FILAS][MAX_COLS] = {0};
    Casilla primerPaso[MAX_FILAS][MAX_COLS];       /* Por qué vecino del origen empieza la ruta a cada casilla. */
    Casilla origen = {filaFantasma, colFantasma};

    *filaSiguiente = filaFantasma;
    *colSiguiente = colFantasma;
    if (hayMuroEnMapa(j, filaFantasma, colFantasma) || hayMuroEnMapa(j, filaJugador, colJugador))
        return 0;
    if (filaFantasma == filaJugador && colFantasma == colJugador)
        return 0;                                  /* Ya está en la casilla objetivo. */

    pendientes.casillas[pendientes.fin++] = origen;
    visitada[filaFantasma][colFantasma] = 1;

    while (pendientes.inicio < pendientes.fin) {
        Casilla actual = pendientes.casillas[pendientes.inicio++];  /* Lee el primero y adelanta la lectura. */
        for (int i = 0; i < 4; i++) {
            int f = actual.fila + movimientos[i].fila;
            int c = actual.columna + movimientos[i].columna;
            if (hayMuroEnMapa(j, f, c) || visitada[f][c])
                continue;

            Casilla vecina = {f, c};
            visitada[f][c] = 1;                    /* Cada casilla entra una sola vez. */
            /* Para un vecino directo, el primer paso es el propio vecino.
             * Más lejos, se hereda el primer paso que nos trajo hasta aquí.
             * Ejemplo: de (5,7) a (7,7) por (6,7), ambas guardan (6,7). */
            if (actual.fila == origen.fila && actual.columna == origen.columna)
                primerPaso[f][c] = vecina;
            else
                primerPaso[f][c] = primerPaso[actual.fila][actual.columna];

            if (f == filaJugador && c == colJugador) {
                *filaSiguiente = primerPaso[f][c].fila;
                *colSiguiente = primerPaso[f][c].columna;
                return 1;
            }
            pendientes.casillas[pendientes.fin++] = vecina;
        }
    }
    return 0;                                      /* El objetivo es inaccesible. */
}

/* Elige la meta del naranja. Las esquinas son casillas transitables del nivel actual. */
static Casilla objetivoPatrulla(Juego *j)
{
    static const Casilla esquinas[4] = {{13, 1}, {1, 1}, {1, 13}, {13, 13}};
    Fantasma *g = &j->fantasmas[NARANJA];
    Casilla destino = esquinas[j->puntoPatrulla];
    if (g->z == destino.fila && g->x == destino.columna)
        j->puntoPatrulla = (j->puntoPatrulla + 1) % 4;  /* Después del índice 3 vuelve al 0. */
    return esquinas[j->puntoPatrulla];
}

/* Restablece posición, destino y velocidad al empezar o reiniciar la partida. */
void Fantasmas_Iniciar(Juego *j)
{
    j->puntoPatrulla = 0;
    j->fantasmas[ROJO] = (Fantasma){.x=7, .z=5, .filaDestino=5, .colDestino=7, .velocidad=2.0f};
    j->fantasmas[NARANJA] = (Fantasma){.x=13, .z=13, .filaDestino=13, .colDestino=13, .velocidad=1.7f};
}

/* En cada centro elige un vecino. Entre dos centros avanza en línea recta. */
static void moverFantasma(Juego *j, int indice, float dt)
{
    Fantasma *g = &j->fantasmas[indice];
    float avance = g->velocidad * dt;              /* Casillas que alcanza a recorrer durante este cuadro. */
    while (avance > 0.0f) {
        if (g->x == g->colDestino && g->z == g->filaDestino) {
            /* El dibujo usa posiciones con decimales. Para buscar en el mapa,
             * redondeamos al centro más cercano: z da la fila y x la columna. */
            Casilla jugador = {(int)floorf(j->jugador.z + 0.5f), (int)floorf(j->jugador.x + 0.5f)};
            Casilla objetivo = jugador;
            if (indice == NARANJA)
                objetivo = objetivoPatrulla(j);
            if (!Fantasma_ElegirPaso(j, (int)g->z, (int)g->x, objetivo.fila, objetivo.columna,
                                     &g->filaDestino, &g->colDestino))
                return;                            /* Espera si ya llegó al objetivo o no hay ruta. */
            g->angulo = atan2f(g->colDestino - g->x, g->filaDestino - g->z); /* Mira hacia el paso elegido. */
        }

        float dx = g->colDestino - g->x;
        float dz = g->filaDestino - g->z;
        float distancia = fabsf(dx) + fabsf(dz);   /* Solo uno de los dos ejes cambia. */
        if (avance >= distancia) {
            g->x = g->colDestino;
            g->z = g->filaDestino;
            avance -= distancia;                   /* La distancia sobrante se aprovecha en el siguiente tramo. */
        } else {
            g->x += avance * dx / distancia;
            g->z += avance * dz / distancia;
            return;
        }
    }
}

/* Durante los primeros tres segundos, PacMan puede empezar a caminar. Después se mueve cada fantasma y se comprueba el contacto en el plano XZ. */
void Fantasmas_Actualizar(Juego *j, float dt)
{
    if (j->estado != JUEGO_ACTIVO || j->tiempo <= 3.0f)
        return;
    dt = fminf(dt, j->tiempo - 3.0f);              /* Solo cuenta la parte del cuadro posterior a la espera. */
    for (int i = 0; i < NUM_FANTASMAS; i++) {
        moverFantasma(j, i, dt);
        float dx = j->fantasmas[i].x - j->jugador.x;
        float dz = j->fantasmas[i].z - j->jugador.z;
        float contacto = j->jugador.radio + 0.22f;  /* Distancia de contacto entre centros en el piso. */
        if (dx * dx + dz * dz <= contacto * contacto) {
            j->estado = JUEGO_PERDIDO;
            j->tituloPendiente = 1;                /* El siguiente cuadro mostrará la derrota en el título. */
            return;
        }
    }
}
