#include <stdio.h>
#include <math.h>
#include "raylib.h"
#include "simulador.h"

#define ANCHO 1000
#define ALTO 600
#define MARGEN 80

//Convierte un tiempo (s) en la posicion horizontal de la ventana (en pixeles)
float pixel_x (double t, double t_max){
    return MARGEN + (float)(t / t_max) * (ANCHO - 2*MARGEN);
}

//Convierte un desplazamiento (m) en la posicion vertical de la ventana (en pixeles)
//El cero queda en el centro de la ventana, los valores positivos van hacia arriba
float pixel_y (double x, double limite){
    return ALTO/2 - (float)(x / limite) * ((ALTO - 2*MARGEN) / 2);
}

//Grafica el desplazamiento en funcion del tiempo, se cierra con ESC
int graficar_raylib (Estado *resultados, int total_pasos){
    if(resultados == NULL || total_pasos < 2){
        printf("No hay datos suficientes para graficar\n");
        return 0;
    }

    //Datos para la escala: el tiempo final y el mayor desplazamiento (en valor absoluto)
    double t_max = resultados[total_pasos-1].tiempoActual;
    double limite = 0.0;
    for(int i=0; i<total_pasos; i++){
        if(fabs(resultados[i].posicionActual) > limite){
            limite = fabs(resultados[i].posicionActual);
        }
    }
    if(limite == 0.0){ //Si la masa nunca se mueve, se evita dividir entre cero
        limite = 1.0;
    }

    //Bordes de la zona del grafico
    int x_izq = MARGEN;
    int x_der = ANCHO - MARGEN;
    int y_centro = ALTO/2;

    InitWindow(ANCHO, ALTO, "Simulador de vibraciones mecanicas");
    SetTargetFPS(60);

    //Para no dibujar miles de lineas por cuadro, se toma 1 punto por cada pixel de ancho
    int paso = total_pasos / (x_der - x_izq);
    if(paso < 1) paso = 1;

    while(!WindowShouldClose()){
        BeginDrawing();
        ClearBackground(RAYWHITE);

        //Ejes: el vertical es el desplazamiento, el horizontal es el tiempo (donde el desplazamiento es 0)
        DrawLine(x_izq, MARGEN, x_izq, ALTO - MARGEN, BLACK);
        DrawLine(x_izq, y_centro, x_der, y_centro, BLACK);

        //Nombres de los ejes
        DrawText("Desplazamiento (m)", x_izq + 10, MARGEN - 25, 18, BLACK);
        DrawText("Tiempo (s)", x_der - 90, y_centro + 10, 18, BLACK);

        //Valores de los extremos para poder leer la escala
        DrawText(TextFormat("%.3g", limite), 5, MARGEN, 16, GRAY);
        DrawText(TextFormat("%.3g", -limite), 5, ALTO - MARGEN - 16, 16, GRAY);
        DrawText(TextFormat("%.2f", t_max), x_der - 30, y_centro - 25, 16, GRAY);

        //Curva: se une cada punto con el anterior mediante una linea
        for(int i=paso; i<total_pasos; i+=paso){
            Vector2 anterior = { pixel_x(resultados[i-paso].tiempoActual, t_max), pixel_y(resultados[i-paso].posicionActual, limite) };
            Vector2 actual = { pixel_x(resultados[i].tiempoActual, t_max), pixel_y(resultados[i].posicionActual, limite) };
            DrawLineEx(anterior, actual, 2.0f, BLUE);
        }

        EndDrawing();
    }

    CloseWindow();
    return 1;
}