/*
 * malla.c
 * ---------------------------------------------------------------------------
 * Crea en la tarjeta de video las figuras del juego: un cubo, una esfera y
 * un cuadrado que cubre toda la pantalla.
 * ---------------------------------------------------------------------------
 */
#include <glad/glad.h>
#include <stdlib.h>
#include <math.h>
#include "malla.h"
#include "matematicas.h"

/* Explica a OpenGL el formato de los vértices: 6 números por vértice,
 * primero la posición (x, y, z) y luego la normal (nx, ny, nz). */
void configurarPosicionYNormal(void)
{
    /* Atributo 0 = posición: 3 floats; cada vértice mide 6 floats;
     * la posición empieza en el byte 0. */
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    /* Atributo 1 = normal: empieza después de los 3 floats de posición. */
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
}

/* ------------------------------------------------------------------------
 * CUBO de lado 1 centrado en el origen (de -0.5 a 0.5).
 * Son los 36 vértices con normales del capítulo "Basic Lighting".
 * Cada cara tiene su propia normal, por eso las esquinas se repiten
 * (una esquina toca 3 caras que miran hacia lados distintos).
 * ---------------------------------------------------------------------- */
Malla Malla_CrearCubo(void)
{
    float v[] = {
        /* posición              normal     */
        -0.5f,-0.5f,-0.5f,  0, 0,-1,   0.5f,-0.5f,-0.5f,  0, 0,-1,   0.5f, 0.5f,-0.5f,  0, 0,-1,
         0.5f, 0.5f,-0.5f,  0, 0,-1,  -0.5f, 0.5f,-0.5f,  0, 0,-1,  -0.5f,-0.5f,-0.5f,  0, 0,-1,

        -0.5f,-0.5f, 0.5f,  0, 0, 1,   0.5f,-0.5f, 0.5f,  0, 0, 1,   0.5f, 0.5f, 0.5f,  0, 0, 1,
         0.5f, 0.5f, 0.5f,  0, 0, 1,  -0.5f, 0.5f, 0.5f,  0, 0, 1,  -0.5f,-0.5f, 0.5f,  0, 0, 1,

        -0.5f, 0.5f, 0.5f, -1, 0, 0,  -0.5f, 0.5f,-0.5f, -1, 0, 0,  -0.5f,-0.5f,-0.5f, -1, 0, 0,
        -0.5f,-0.5f,-0.5f, -1, 0, 0,  -0.5f,-0.5f, 0.5f, -1, 0, 0,  -0.5f, 0.5f, 0.5f, -1, 0, 0,

         0.5f, 0.5f, 0.5f,  1, 0, 0,   0.5f, 0.5f,-0.5f,  1, 0, 0,   0.5f,-0.5f,-0.5f,  1, 0, 0,
         0.5f,-0.5f,-0.5f,  1, 0, 0,   0.5f,-0.5f, 0.5f,  1, 0, 0,   0.5f, 0.5f, 0.5f,  1, 0, 0,

        -0.5f,-0.5f,-0.5f,  0,-1, 0,   0.5f,-0.5f,-0.5f,  0,-1, 0,   0.5f,-0.5f, 0.5f,  0,-1, 0,
         0.5f,-0.5f, 0.5f,  0,-1, 0,  -0.5f,-0.5f, 0.5f,  0,-1, 0,  -0.5f,-0.5f,-0.5f,  0,-1, 0,

        -0.5f, 0.5f,-0.5f,  0, 1, 0,   0.5f, 0.5f,-0.5f,  0, 1, 0,   0.5f, 0.5f, 0.5f,  0, 1, 0,
         0.5f, 0.5f, 0.5f,  0, 1, 0,  -0.5f, 0.5f, 0.5f,  0, 1, 0,  -0.5f, 0.5f,-0.5f,  0, 1, 0
    };
    Malla m;

    m.ebo = 0;
    m.numIndices = 0;
    m.numVertices = 36;

    glGenVertexArrays(1, &m.vao);      /* 1) crear el VAO                  */
    glGenBuffers(1, &m.vbo);           /* 2) crear el VBO                  */
    glBindVertexArray(m.vao);          /* 3) activar el VAO                */
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    /* 4) Copiar los vértices a la tarjeta de video.
     *    GL_STATIC_DRAW = los datos no van a cambiar. */
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
    configurarPosicionYNormal();       /* 5) explicar el formato           */
    glBindVertexArray(0);              /* 6) desactivar el VAO             */
    return m;
}

/* ------------------------------------------------------------------------
 * ESFERA de radio 1, como un globo terráqueo:
 *   - "pilas"    = rebanadas horizontales (latitud)
 *   - "sectores" = gajos verticales (longitud)
 * Como la esfera mide 1 de radio y está en el origen, la normal de cada
 * vértice es igual a su posición.
 * ---------------------------------------------------------------------- */
/*
 * ALTERNATIVA: una "icoesfera" (un icosaedro subdividido) tiene triángulos
 * más parejos, o se podría cargar un modelo .obj con Assimp (capítulo "Model
 * Loading"). En OpenGL antiguo existían gluSphere() y glutSolidSphere(),
 * pero no funcionan en el perfil "core" 3.3. Esta esfera es la más fácil de
 * entender y de calcular a mano.
 */
Malla Malla_CrearEsfera(int sectores, int pilas)
{
    int numVert = (pilas + 1) * (sectores + 1);
    float *v = (float *)malloc(sizeof(float) * 6 * numVert);
    unsigned int *ind = (unsigned int *)malloc(sizeof(unsigned int) * 6 * pilas * sectores);
    int i, j;
    int k = 0;     /* posición actual en el arreglo de vértices */
    int n = 0;     /* posición actual en el arreglo de índices  */
    Malla m;

    /* --- Vértices: recorremos la latitud (phi) y la longitud (theta) --- */
    for (i = 0; i <= pilas; i++) {
        float phi = PI_F / 2.0f - PI_F * (float)i / (float)pilas;   /* de +90° a -90° */
        float y = sinf(phi);
        float radioAnillo = cosf(phi);
        for (j = 0; j <= sectores; j++) {
            float theta = 2.0f * PI_F * (float)j / (float)sectores; /* de 0° a 360° */
            float x = radioAnillo * cosf(theta);
            float z = radioAnillo * sinf(theta);
            /* posición */
            v[k] = x;  v[k + 1] = y;  v[k + 2] = z;
            /* normal (igual a la posición) */
            v[k + 3] = x;  v[k + 4] = y;  v[k + 5] = z;
            k = k + 6;
        }
    }

    /* --- Índices: cada cuadrito entre dos anillos son 2 triángulos ---
     * Con índices (EBO) cada vértice se comparte entre varios triángulos
     * en lugar de repetirse (capítulo "Hello Triangle").
     * Los triángulos van en sentido antihorario vistos desde afuera, que es
     * lo que OpenGL considera la "cara de enfrente". Lo necesitamos para
     * pintar distinto el interior de la boca de PacMan. */
    for (i = 0; i < pilas; i++) {
        for (j = 0; j < sectores; j++) {
            int a = i * (sectores + 1) + j;   /* vértice del anillo de arriba */
            int b = a + sectores + 1;         /* vértice del anillo de abajo  */

            if (i != 0) {               /* en el polo norte sobra este triángulo */
                ind[n] = a;      ind[n + 1] = a + 1;  ind[n + 2] = b;
                n = n + 3;
            }
            if (i != pilas - 1) {       /* en el polo sur sobra este triángulo   */
                ind[n] = a + 1;  ind[n + 1] = b + 1;  ind[n + 2] = b;
                n = n + 3;
            }
        }
    }

    m.numVertices = 0;
    m.numIndices = n;
    glGenVertexArrays(1, &m.vao);
    glGenBuffers(1, &m.vbo);
    glGenBuffers(1, &m.ebo);
    glBindVertexArray(m.vao);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * numVert, v, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ebo);   /* el VAO recuerda el EBO */
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(unsigned int) * n, ind, GL_STATIC_DRAW);
    configurarPosicionYNormal();
    glBindVertexArray(0);

    /* La tarjeta de video ya tiene su copia: liberamos la memoria. */
    free(v);
    free(ind);
    return m;
}

/* ------------------------------------------------------------------------
 * Cuadrado que cubre toda la pantalla (de -1 a 1 en x e y), formado por
 * dos triángulos. Solo tiene posición en 2D.
 * ---------------------------------------------------------------------- */
Malla Malla_CrearCuadroPantalla(void)
{
    float v[] = {
        -1.0f, -1.0f,   1.0f, -1.0f,   1.0f,  1.0f,
        -1.0f, -1.0f,   1.0f,  1.0f,  -1.0f,  1.0f
    };
    Malla m;

    m.ebo = 0;
    m.numIndices = 0;
    m.numVertices = 6;
    glGenVertexArrays(1, &m.vao);
    glGenBuffers(1, &m.vbo);
    glBindVertexArray(m.vao);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
    /* Atributo 0 = posición 2D: 2 floats por vértice. */
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    return m;
}

/* Dibuja la malla: con índices si tiene EBO, o directo si no. */
void Malla_Dibujar(Malla *m)
{
    glBindVertexArray(m->vao);
    if (m->numIndices > 0) {
        glDrawElements(GL_TRIANGLES, m->numIndices, GL_UNSIGNED_INT, 0);
    } else {
        glDrawArrays(GL_TRIANGLES, 0, m->numVertices);
    }
    glBindVertexArray(0);
}

/* Borra la malla de la tarjeta de video. */
void Malla_Liberar(Malla *m)
{
    glDeleteVertexArrays(1, &m->vao);
    glDeleteBuffers(1, &m->vbo);
    if (m->ebo != 0) {
        glDeleteBuffers(1, &m->ebo);
    }
}
