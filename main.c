#include <stdio.h>
#include <stdlib.h>
#include "simulador.h"

int main (){
    Parametros p;

    if(!leer_parametros(&p)){
        return 1;
    }
    if(!validar_parametros(p)){
        printf("Parametros invalidos: se necesita m>0, k>0, c>=0, 0<dt<=tMax y tipo de fuerza 1, 2 o 3\n");
        return 1;
    }

    clasificar_amortiguamiento(p);

    int total_pasos;
    Estado *resultados = ejecutar_simulacion(p, &total_pasos);
    if(resultados == NULL){
        printf("No se pudo realizar la simulacion\n");
        return 1;
    }

    double x_max, t_estabilizacion;
    calcular_estadisticas(resultados, total_pasos, &x_max, &t_estabilizacion);
    printf("Desplazamiento maximo: %.6f m\n", x_max);
    printf("Tiempo de estabilizacion (5%%): %.3f s\n", t_estabilizacion);

    if(generar_csv("resultados.csv", resultados, total_pasos)){
        printf("Serie temporal guardada en resultados.csv (%d filas)\n", total_pasos);
    }

    graficar_raylib(resultados, total_pasos); //Abre la ventana con el grafico, se cierra con ESC

    free(resultados);
    return 0;
}