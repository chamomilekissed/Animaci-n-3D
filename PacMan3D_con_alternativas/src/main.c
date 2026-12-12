/*
 * main.c  -  PacMan 3D en primera persona
 * ---------------------------------------------------------------------------
 * Equivale a program.cpp del juego Breakout de LearnOpenGL:
 *   1. Crea la ventana con GLFW y carga OpenGL 3.3 con GLAD.
 *   2. Registra las funciones que reciben el teclado y los
 *      cambios de tamaño de la ventana.
 *   3. Repite el "ciclo del juego": entrada -> actualizar -> dibujar.
 *
 * Controles:
 *   WASD o flechas: seguir de frente, dar media vuelta o pedir un giro.
 *   C : cambiar 1a / 3a persona             Enter : reiniciar al ganar o perder
 *   Esc : salir
 * ---------------------------------------------------------------------------
 */

/* GLAD siempre va antes que GLFW: GLAD trae los encabezados de OpenGL y
 * GLFW revisa si ya se incluyeron (el libro lo advierte en "Hello Window"). */
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <stdio.h>
#include "juego.h"

#define ANCHO_INICIAL 1024
#define ALTO_INICIAL  720

/* El juego es una variable global porque las funciones que llama GLFW
 * (callbacks) no pueden recibir parámetros nuestros. Breakout hace lo mismo. */
Juego juego;
/*
 * ALTERNATIVA: glfwSetWindowUserPointer() permite guardar un apuntador al
 * juego dentro de la ventana y evitar la variable global. Es más "limpio",
 * pero agrega pasos que distraen de lo importante.
 */

/* Para el mouse: recordar la posición anterior (capítulo Camera). */
float ultimoX = ANCHO_INICIAL / 2.0f;
float ultimoY = ALTO_INICIAL / 2.0f;
int   primerMouse = 1;

/* ------------------------------ Callbacks -------------------------------- */

/* GLFW llama a esta función cada vez que se presiona o suelta una tecla.
 * Los parámetros scancode y mods no los usamos, pero GLFW exige que existan. */
void callbackTeclado(GLFWwindow *ventana, int tecla, int scancode, int accion, int mods)
{
    if (tecla == GLFW_KEY_ESCAPE && accion == GLFW_PRESS) {
        glfwSetWindowShouldClose(ventana, 1);
    }

    if (tecla >= 0 && tecla < MAX_TECLAS) {
        if (accion == GLFW_PRESS) {
            juego.teclas[tecla] = 1;
            /* Dirección en la que PacMan está caminando. */
            int df = juego.jugador.df;
            int dc = juego.jugador.dc;

            /* Al inicio está quieto, mirando hacia arriba del mapa. */
            if (df == 0 && dc == 0) {
                df = -1;
                dc = 0;
            }

            if (tecla == GLFW_KEY_UP || tecla == GLFW_KEY_W) {
                /* W o flecha arriba: seguir de frente. */
                juego.jugador.dfSolicitada = df;
                juego.jugador.dcSolicitada = dc;
            } 
            else if (tecla == GLFW_KEY_DOWN || tecla == GLFW_KEY_S) {
                /* S o flecha abajo: dar media vuelta. */
                juego.jugador.dfSolicitada = -df;
                juego.jugador.dcSolicitada = -dc;
            } 
            else if (tecla == GLFW_KEY_RIGHT || tecla == GLFW_KEY_D) {
                /* D o flecha derecha: girar a la derecha de PacMan. */
                juego.jugador.dfSolicitada = dc;
                juego.jugador.dcSolicitada = -df;
            } 
            else if (tecla == GLFW_KEY_LEFT || tecla == GLFW_KEY_A) {
                /* A o flecha izquierda: girar a la izquierda de PacMan. */
                juego.jugador.dfSolicitada = -dc;
                juego.jugador.dcSolicitada = df;
            }  
            
        } 
        
        else if (accion == GLFW_RELEASE) {
            juego.teclas[tecla] = 0;
            juego.teclasProcesadas[tecla] = 0;   /* ya se puede volver a usar */
        }
    }
}
/*
 * ALTERNATIVA: leer el teclado con glfwGetKey() dentro del ciclo, como hace
 * el libro en los capítulos de cámara. Preferimos el callback, igual que
 * Breakout, porque así sabemos cuándo se SUELTA la tecla y evitamos
 * repeticiones con teclasProcesadas.
 */

/* Control opcional de vista con mouse. La configuración actual usa el giro automático. */
void callbackMouse(GLFWwindow *ventana, double xpos, double ypos)
{
    float dx, dy;

    /* La primera vez solo guardamos la posición, para evitar un salto. */
    if (primerMouse == 1) {
        ultimoX = (float)xpos;
        ultimoY = (float)ypos;
        primerMouse = 0;
    }

    dx = (float)xpos - ultimoX;
    dy = ultimoY - (float)ypos;   /* al revés: en la pantalla y crece hacia abajo */
    ultimoX = (float)xpos;
    ultimoY = (float)ypos;

    Camara_ProcesarMouse(&juego.camara, dx, dy);
}

/* GLFW llama a esta función si cambia el tamaño de la ventana. Ajustamos el
 * área de dibujo y la proporción para que la imagen no se vea estirada. */
void callbackTamano(GLFWwindow *ventana, int ancho, int alto)
{
    glViewport(0, 0, ancho, alto);
    juego.ancho = ancho;
    juego.alto = alto;
}

/* Escribe el marcador en el título de la ventana. */
/*
 * ALTERNATIVA: dibujar texto en la pantalla con FreeType (capítulo "Text
 * Rendering", lo usa Breakout para las vidas). Se ve mejor, pero necesita
 * otra biblioteca y otro shader; el título basta para mostrar los puntos.
 */
void actualizarTitulo(GLFWwindow *ventana)
{
    char titulo[200];

    if (juego.estado == JUEGO_PERDIDO) {
        sprintf(titulo, "PacMan 3D  |  Te alcanzo un fantasma! Puntos: %d  |  Enter = jugar otra vez", juego.puntos);
    } else if (juego.estado == JUEGO_GANADO) {
        sprintf(titulo, "PacMan 3D  |  GANASTE! Puntos: %d  |  Enter = jugar otra vez",
                juego.puntos);
    } else if (juego.camara.modo == CAM_PRIMERA_PERSONA) {
        sprintf(titulo, "PacMan 3D  |  Puntos: %d  |  Bolitas: %d  |  Camara: 1a persona (C)",
                juego.puntos, juego.bolitasRestantes);
    } else {
        sprintf(titulo, "PacMan 3D  |  Puntos: %d  |  Bolitas: %d  |  Camara: 3a persona (C)",
                juego.puntos, juego.bolitasRestantes);
    }
    glfwSetWindowTitle(ventana, titulo);
    juego.tituloPendiente = 0;
}

/* --------------------------------- main ---------------------------------- */

int main(void)
{
    GLFWwindow *ventana;
    int anchoFB, altoFB;
    float ultimoCuadro, ahora, dt;

    /* 1) Iniciar GLFW y pedir OpenGL 3.3 "core" (sin funciones antiguas). */
    if (!glfwInit()) {
        printf("No se pudo iniciar GLFW\n");
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);   /* necesario en macOS */
#endif

    /* 2) Crear la ventana y activar su contexto de OpenGL. */
    ventana = glfwCreateWindow(ANCHO_INICIAL, ALTO_INICIAL, "PacMan 3D", NULL, NULL);
    if (ventana == NULL) {
        printf("No se pudo crear la ventana (la tarjeta debe soportar OpenGL 3.3)\n");
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(ventana);

    /* 3) Cargar las funciones de OpenGL con GLAD. */
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        printf("No se pudo iniciar GLAD\n");
        return -1;
    }
    /*
     * ALTERNATIVA: GLEW hace lo mismo con glewInit(). El libro usa GLAD, que
     * es más ligero porque solo incluye las funciones de la versión elegida.
     */

    /* 4) Registrar teclado y tamaño de ventana. La cámara sigue el rumbo de PacMan. */
    glfwSetKeyCallback(ventana, callbackTeclado);
    //glfwSetCursorPosCallback(ventana, callbackMouse);
    glfwSetFramebufferSizeCallback(ventana, callbackTamano);
    //glfwSetInputMode(ventana, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    /* 5) Configuración de OpenGL. En pantallas Retina el área de dibujo
     *    (framebuffer) mide más que la ventana, por eso pedimos su tamaño. */
    glfwGetFramebufferSize(ventana, &anchoFB, &altoFB);
    glViewport(0, 0, anchoFB, altoFB);
    glEnable(GL_DEPTH_TEST);     /* lo cercano tapa lo lejano            */
    glEnable(GL_BLEND);          /* transparencia para las mandíbulas    */
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    /* 6) Preparar el juego: shaders, figuras y nivel. */
    Juego_Iniciar(&juego, anchoFB, altoFB);

    /* 7) Ciclo principal. dt (deltaTime) = lo que tardó el cuadro anterior. */
    ultimoCuadro = (float)glfwGetTime();
    while (!glfwWindowShouldClose(ventana)) {
        ahora = (float)glfwGetTime();
        dt = ahora - ultimoCuadro;
        ultimoCuadro = ahora;
        /* Si la ventana se congela (por ejemplo al arrastrarla), dt puede
         * ser muy grande y PacMan atravesaría paredes. Lo limitamos. */
        if (dt > 0.05f) {
            dt = 0.05f;
        }

        glfwPollEvents();                    /* leer teclado y mouse      */

        Juego_ProcesarEntrada(&juego, dt);   /* mover a PacMan            */
        Juego_Actualizar(&juego, dt);        /* comer, puntos, ganar      */

        glClearColor(0.01f, 0.01f, 0.03f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        Juego_Dibujar(&juego);               /* dibujar la escena         */

        if (juego.tituloPendiente == 1) {
            actualizarTitulo(ventana);
        }

        /* Doble búfer: dibujamos en una imagen escondida y luego la
         * intercambiamos con la visible, para no ver la imagen a medias. */
        glfwSwapBuffers(ventana);
    }

    /* 8) Liberar todo antes de salir. */
    Juego_Liberar(&juego);
    glfwTerminate();
    return 0;
}
