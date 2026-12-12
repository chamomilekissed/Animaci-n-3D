/*
 * fantasma.h
 * ---------------------------------------------------------------------------
 * Declara las funciones que usa el juego para colocar a los dos fantasmas
 * y actualizar su movimiento en cada cuadro. La búsqueda recibe una casilla
 * de origen y una meta, y entrega el siguiente paso en filaSiguiente y
 * colSiguiente. Las posiciones y velocidades se guardan en Juego.
 * ---------------------------------------------------------------------------
 */
#ifndef FANTASMA_H
#define FANTASMA_H

#include "juego.h"

int Fantasma_ElegirPaso(const Juego *j, int filaFantasma, int colFantasma,
                        int filaJugador, int colJugador,
                        int *filaSiguiente, int *colSiguiente);  /* 1 si encontró un paso; 0 si se queda en el origen. */
void Fantasmas_Iniciar(Juego *j);                      /* Coloca a los dos fantasmas. */
void Fantasmas_Actualizar(Juego *j, float dt);          /* Elige sus rutas, los mueve y revisa el contacto. */

#endif
