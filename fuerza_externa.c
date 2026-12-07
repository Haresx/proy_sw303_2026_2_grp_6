#include <stdio.h>
#include <math.h>
#include "simulador.h"

double calcular_fuerza (double t, int tipo_fuerza, double Fo, double omega, double tImpulso){
    switch(tipo_fuerza){
        case 1: return Fo;

        case 2: return Fo * sin(omega * t);

        case 3: if(t < tImpulso){
                    return Fo;
        } else return 0.0;

        default: return 0.0;
    }
}