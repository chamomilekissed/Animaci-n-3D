/*
 * camara.c
 * ---------------------------------------------------------------------------
 * Funciones de la cámara (capítulo "Camera" del libro).
 * ---------------------------------------------------------------------------
 */
#include <math.h>
#include "camara.h"

void Camara_Iniciar(Camara *c, float yaw)
{
    c->posicion     = v3(0.0f, 0.0f, 0.0f);
    c->arribaMundo  = v3(0.0f, 1.0f, 0.0f);
    c->yaw          = yaw;
    c->pitch        = 0.0f;
    c->sensibilidad = 0.1f;               /* mismo valor que usa el libro */
    c->modo         = CAM_TERCERA_PERSONA;  /* Al abrir el juego vemos a PacMan desde atrás. C alterna la vista. */
    Camara_ActualizarVectores(c);
}

/* Convierte el movimiento del mouse en giro de la cámara. */
void Camara_ProcesarMouse(Camara *c, float dx, float dy)
{
    c->yaw   = c->yaw   + dx * c->sensibilidad;
    c->pitch = c->pitch + dy * c->sensibilidad;

    /* Limitamos el pitch para no "dar la vuelta" al mirar arriba o abajo.
     * A 90° el frente queda paralelo a "arriba" y la imagen se voltea.
     * En PacMan basta con poder mirar un poco arriba y abajo. */
    c->pitch = limitar(c->pitch, -45.0f, 45.0f);

    Camara_ActualizarVectores(c);
}

/* Calcula el vector "frente" con la fórmula del libro:
 *   x = cos(yaw) * cos(pitch)
 *   y = sin(pitch)
 *   z = sin(yaw) * cos(pitch)                                              */
/*
 * ALTERNATIVA: guardar la orientación como cuaternión evita el problema del
 * "gimbal lock", pero como esta cámara nunca rueda de lado, los ángulos de
 * Euler bastan y son mucho más fáciles de explicar.
 */
void Camara_ActualizarVectores(Camara *c)
{
    float y = radianes(c->yaw);
    float p = radianes(c->pitch);
    Vec3 f = v3(cosf(y) * cosf(p), sinf(p), sinf(y) * cosf(p));
    c->frente = v3_normalizar(f);
}

/* Alterna entre primera y tercera persona. */
void Camara_CambiarModo(Camara *c)
{
    if (c->modo == CAM_PRIMERA_PERSONA) {
        c->modo = CAM_TERCERA_PERSONA;
    } else {
        c->modo = CAM_PRIMERA_PERSONA;
    }
}

Vec3 Camara_FrentePlano(Camara *c)
{
    float y = radianes(c->yaw);
    return v3(cosf(y), 0.0f, sinf(y));
}

Mat4 Camara_Seguir(Camara *c, Vec3 posJugador, float alturaOjos)
{
    Vec3 objetivo;
    Vec3 atras;

    if (c->modo == CAM_PRIMERA_PERSONA) {
        /* Los ojos están dentro de PacMan: misma x y z, a la altura de los
         * ojos. Miramos hacia posicion + frente, igual que en el libro. */
        c->posicion = v3(posJugador.x, alturaOjos, posJugador.z);
        objetivo = v3_suma(c->posicion, c->frente);
        return m4_mirarA(c->posicion, objetivo, c->arribaMundo);
    }

    /* Tercera persona: nos ponemos 2.2 unidades detrás de PacMan y 1.6
     * arriba, y miramos hacia él. */
    objetivo = v3(posJugador.x, alturaOjos, posJugador.z);
    atras = v3_escala(Camara_FrentePlano(c), -2.2f);
    c->posicion = v3_suma(v3_suma(objetivo, atras), v3(0.0f, 1.6f, 0.0f));
    return m4_mirarA(c->posicion, objetivo, c->arribaMundo);
}
/*
 * ALTERNATIVA: una cámara desde arriba (como el PacMan original) se haría con
 * posicion = jugador + (0, 12, 0.01). La cámara de atrás se siente más 3D y
 * deja ver la boca de PacMan.
 */
