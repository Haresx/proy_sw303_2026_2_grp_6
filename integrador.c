#include <math.h>
#include "simulador.h"
#include "integrador.h"

double calcular_aceleracion(double t, double x, double v, Parametros p) {
    
<<<<<<< Updated upstream
    double fuerza = calcular_fuerza(t, p); 
=======
    double fuerza = calcular_fuerza(t, p.tipoFuerza, p.Fo, p.omega, p.tImpulso); 
>>>>>>> Stashed changes
    return (fuerza - (p.c * v) - (p.k * x)) / p.m; //formula de la segunda derivada despejada(aceleracion)
}

void runge_kutta4(Parametros p, Estado *resultados, int *total_pasos) { 
    if (p.dt <= 0.0 || p.tMax <= 0.0 || p.m <= 0.0) {
        *total_pasos = 0;
        return;
    }
    
    double t = 0.0; 
    double x = p.x0; 
    double v = p.v0; 
    double dt = p.dt; 

    int n_pasos = (int)round(p.tMax / dt);

    // Valores iniciales
    resultados[0].tiempoActual = t;
    resultados[0].posicionActual = x;
    resultados[0].velocidadActual = v;


    //Como es una edo de segundo orden se usa una matriz posicion-velocidad
    for (int i = 0; i < n_pasos; i++) {
        
        double k1x = v;
        double k1v = calcular_aceleracion(t, x, v, p);

        double k2x = v + k1v * (dt / 2.0);
        double k2v = calcular_aceleracion(t + (dt / 2.0), x + k1x * (dt / 2.0), v + k1v * (dt / 2.0), p); 

        double k3x = v + k2v * (dt / 2.0);
        double k3v = calcular_aceleracion(t + (dt / 2.0), x + k2x * (dt / 2.0), v + k2v * (dt / 2.0), p); 


        double k4x = v + k3v * dt;
        double k4v = calcular_aceleracion(t + dt, x + k3x * dt, v + k3v * dt, p);


        x = x + (dt / 6.0) * (k1x + 2.0 * k2x + 2.0 * k3x + k4x);
        v = v + (dt / 6.0) * (k1v + 2.0 * k2v + 2.0 * k3v + k4v);
        t = i*dt; 

        //se guarda el estado en el arreglo de resultados(se usara en graficarlo mas tarde)
        resultados[i+1].tiempoActual = (i+1)*dt;
        resultados[i+1].posicionActual = x;
        resultados[i+1].velocidadActual = v;
    
    }

   
    *total_pasos = n_pasos+1;
}