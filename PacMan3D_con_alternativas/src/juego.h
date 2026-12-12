/*
 * juego.h
 * ---------------------------------------------------------------------------
 * Datos y funciones del juego. Es la versión en C de la clase "Game" del
 * juego Breakout del libro, que se organiza en pasos que se repiten en
 * cada cuadro (frame):
 *     ProcessInput -> Update -> Render
 * Aquí se llaman:
 *     Juego_ProcesarEntrada -> Juego_Actualizar -> Juego_Dibujar
 * Como C no tiene clases, todos los datos van en el struct "Juego" y cada
 * función recibe un apuntador a él.
 * ---------------------------------------------------------------------------
 */
#ifndef JUEGO_H
#define JUEGO_H

#include "camara.h"
#include "malla.h"

#define MAX_FILAS   32
#define MAX_COLS    32
#define MAX_BOLITAS (MAX_FILAS * MAX_COLS)
#define MAX_TECLAS  1024

/* Estados de la partida. */
#define JUEGO_ACTIVO 0
#define JUEGO_GANADO 1
#define JUEGO_PERDIDO 2
#define ROJO 0
#define NARANJA 1
#define NUM_FANTASMAS 2

/* Cada bolita pasa por 3 estados: viva -> comiéndose (animación) -> comida */
#define BOLITA_COMIDA     0
#define BOLITA_VIVA       1
#define BOLITA_COMIENDOSE 2

typedef struct {
    float x;             /* posición en el piso (la altura es fija)      */
    float z;
    float radio;         /* para chocar, PacMan se trata como un círculo */
    float velocidad;     /* casillas por segundo                         */
    int   moviendose;    /* 1 si se movió en este cuadro, 0 si no        */
    int df;   /* Cambio de fila */
    int dc;   /* Cambio de columna */
    int dfSolicitada; /* Cambio de fila que pide el jugador */
    int dcSolicitada; /*Cambio de columna que pide el jugador*/
    int filaDestino;  /* Fila de la casilla a la que se dirige PacMan. */
    int colDestino;   /* Columna de esa misma casilla. */
    float distanciaPendiente;  /* Distancia que falta para llegar al centro de la casilla destino. */

} Jugador;

typedef struct {
    float x, z;                  /* Posición que se dibuja en cada cuadro. */
    int filaDestino, colDestino; /* Centro de la siguiente casilla. */
    float velocidad;             /* Casillas por segundo. */
    float angulo;                /* Giro de la cara en radianes. Cero mira hacia +Z. */
} Fantasma;

typedef struct {
    float x;
    float z;
    int   estado;        /* BOLITA_VIVA, BOLITA_COMIENDOSE o BOLITA_COMIDA */
    int   grande;        /* 1 = bolita grande ('o' en el mapa)             */
    float t;             /* tiempo que lleva la animación de comer         */
} Bolita;

typedef struct {
    int estado;                   /* JUEGO_ACTIVO o JUEGO_GANADO          */
    int ancho;                    /* tamaño de la ventana en píxeles      */
    int alto;

    /* Igual que en Breakout: "teclas" dice si la tecla está presionada y
     * "teclasProcesadas" evita que una sola pulsación cuente varias veces. */
    int teclas[MAX_TECLAS];
    int teclasProcesadas[MAX_TECLAS];

    /* El laberinto como texto: '#' pared, '.' bolita, 'o' bolita grande,
     * 'P' inicio de PacMan, ' ' pasillo vacío. */
    char mapa[MAX_FILAS][MAX_COLS + 1];
    int  filas;
    int  cols;

    Jugador jugador;
    Fantasma fantasmas[NUM_FANTASMAS];
    int puntoPatrulla;              /* Próxima esquina del fantasma naranja. */
    Camara  camara;

    Bolita bolitas[MAX_BOLITAS];
    int    numBolitas;
    int    bolitasRestantes;
    int    puntos;

    float tiempo;                 /* segundos desde que empezó el nivel   */
    float cierreBoca;             /* 0 = boca abierta ... 1 = cerrada     */
    float temporizadorMordida;    /* mayor a 0 mientras dura una mordida  */
    int   tituloPendiente;        /* 1 = hay que actualizar el título     */

    /* Recursos de OpenGL */
    unsigned int shaderEscena;
    unsigned int shaderBoca;
    Malla cubo;
    Malla esfera;
    Malla cuadro;
} Juego;

void Juego_Iniciar(Juego *j, int ancho, int alto);
void Juego_CargarNivel(Juego *j);
int hayMuroEnMapa(const Juego *j, int f, int c);  /* Fuera del mapa también cuenta como muro. */
void Juego_ProcesarEntrada(Juego *j, float dt);
void Juego_Actualizar(Juego *j, float dt);
void Juego_Dibujar(Juego *j);
void Juego_Liberar(Juego *j);

#endif
