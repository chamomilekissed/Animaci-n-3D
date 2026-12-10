/*
 * camara.h
 * ---------------------------------------------------------------------------
 * Cámara basada en dos ángulos, yaw y pitch, como la clase Camera del
 * capítulo "Camera" del libro. Tiene dos modos:
 *   - Primera persona: la cámara está en los "ojos" de PacMan.
 *   - Tercera persona: la cámara va detrás y arriba de PacMan.
 * ---------------------------------------------------------------------------
 */
#ifndef CAMARA_H
#define CAMARA_H

#include "matematicas.h"

#define CAM_PRIMERA_PERSONA 0
#define CAM_TERCERA_PERSONA 1

typedef struct {
    Vec3  posicion;      /* dónde está la cámara                        */
    Vec3  frente;        /* hacia dónde mira (vector de tamaño 1)       */
    Vec3  arribaMundo;   /* (0, 1, 0): el "arriba" del mundo            */
    float yaw;           /* giro izquierda/derecha, en grados           */
    float pitch;         /* inclinación arriba/abajo, en grados         */
    float sensibilidad;  /* cuánto gira por cada píxel que se mueve el mouse */
    int   modo;          /* CAM_PRIMERA_PERSONA o CAM_TERCERA_PERSONA   */
} Camara;

void Camara_Iniciar(Camara *c, float yaw);
void Camara_ProcesarMouse(Camara *c, float dx, float dy);
void Camara_ActualizarVectores(Camara *c);
void Camara_CambiarModo(Camara *c);

/* Frente "plano": hacia dónde mira, pero sin inclinación (y = 0).
 * Sirve para caminar: PacMan no vuela aunque mires hacia arriba. */
Vec3 Camara_FrentePlano(Camara *c);

/* Coloca la cámara según el modo y la posición del jugador, y regresa la
 * matriz de vista. */
Mat4 Camara_Seguir(Camara *c, Vec3 posJugador, float alturaOjos);

#endif
