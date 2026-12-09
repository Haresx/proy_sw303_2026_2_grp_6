#include <stdio.h>
#include <math.h>
#include "simulador.h"

/*
typedef struct{
    double tiempoActual;
    double posicionActual;
    double velocidadActual;
}Estado;
*/

void calcular_estadisticas (Estado *resultados, int total_pasos, double *x_max, double *t_estabilizacion){ 
    if(resultados == NULL || total_pasos <= 0){
        *x_max = 0.0;
        *t_estabilizacion = -2.0;
        return;
    }

    //Hallando desplazamiento maximo
    double xmax_abs = 0.0;
    double xmin_valor = resultados[0].posicionActual;
    double xmax_valor = resultados[0].posicionActual;

    for(int i=0; i< total_pasos; i++){
        double p_actual = resultados[i].posicionActual;
        if( xmax_abs < fabs(p_actual) ){
            xmax_abs = fabs(p_actual);
        }
        if( p_actual < xmin_valor){
            xmin_valor = p_actual;
        }
        if( p_actual > xmax_valor){
            xmax_valor = p_actual;
        }
    }
    *x_max = xmax_abs;

    //Caso borde 
    double rango_pos = xmax_valor - xmin_valor;
    if( rango_pos == 0  ){
        *t_estabilizacion = 0.0;
        return;
    }
   
    double t_final = resultados[total_pasos - 1].tiempoActual;
    double t_inicial = resultados[0].tiempoActual;
    double duracion_total = t_final - t_inicial;

    double ventana_seg = (0.20*duracion_total);
    if (ventana_seg > 1.0 && duracion_total > 2.0) {
        ventana_seg = 1.0; //simulacion larga
    }
    double t_inicio_ventana = (t_final - ventana_seg);

    double min_cola = resultados[total_pasos - 1].posicionActual;
    double max_cola = resultados[total_pasos - 1].posicionActual;

    for (int i = total_pasos - 1; i >= 0; i--) {
        if (resultados[i].tiempoActual < t_inicio_ventana) {
            break;
        }
        double pos = resultados[i].posicionActual;
        if (pos < min_cola) {
            min_cola = pos;
        }
        if (pos > max_cola) {
            max_cola = pos;
        }
    }
    if ( (max_cola - min_cola) > 0.05*rango_pos) {
        *t_estabilizacion = -2.0;
        return;
    }
    //
    double x_final = resultados[total_pasos - 1].posicionActual;

    double max_desviacion = 0.0;
    for (int i = 0; i < total_pasos; i++) {
        double desv = fabs(resultados[i].posicionActual - x_final);
        if (desv > max_desviacion) {
            max_desviacion = desv;
        }
    }

    double condicion = 0.05 * max_desviacion;
    *t_estabilizacion = 0.0;
    
    for(int i=total_pasos-1; i>=0; i--){ //Del final hacia el inicio para detectar el ultimo valor estabilizado ya que al final ya esta estabilizado
        double desv_actual = fabs(resultados[i].posicionActual - x_final);
        if( desv_actual > condicion ){ //Se salio del margen de 5%
            if( i + 1 < total_pasos){ //Se toma la posicion que le sigue debido a que no llego al 5% de tolerancia
                *t_estabilizacion = resultados[i+1].tiempoActual;
            }
            else {
                *t_estabilizacion = -2.0;
            }
            break;
        }
    }
}
