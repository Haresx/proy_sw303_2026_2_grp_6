#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "simulador.h"

Estado* ejecutar_simulacion (Parametros p, int *total_pasos){
    *total_pasos = 0;

    if(!validar_parametros(p)){
        return NULL;
    }

    int n_pasos = (int)round(p.tMax / p.dt);

    Estado *resultados = malloc((n_pasos + 1) * sizeof(Estado));
    if(resultados == NULL){
        printf("No hay memoria suficiente para guardar los resultados\n");
        return NULL;
    }

    runge_kutta4(p, resultados, total_pasos);

    if(*total_pasos <= 0){
        free(resultados);
        return NULL;
    }
    return resultados;
}