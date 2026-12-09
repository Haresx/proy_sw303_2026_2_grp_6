#include <stdio.h>
#include <math.h>
#include "simulador.h"

void ImprimirError () {
    printf("La entrada es invalida o no se pudo leer");
}

//Se realiza la verificacion de cada parametro
int leer_parametros (Parametros *p) {
    printf("Ingrese el valor de la masa m (kg): ");
    if (scanf("%lf",&(p->m)) != 1 || p->m<=0.0 ) {
        ImprimirError();
        return 0;
    }
    
    printf("Ingrese la constante de rigidez del resorte k (N/m): ");
    if (scanf("%lf",&(p->k)) != 1 || p->k <=0.0) {
        ImprimirError();
        return 0;
    }
    
    printf("Ingrese la constante de amortiguamiento c (N*s/m): ");
    if (scanf("%lf",&(p->c)) != 1 || p->c <0.0) {
        ImprimirError();
        return 0;
    }
    
    printf("Ingrese la posicion inicial x0 (m): ");
    if (scanf("%lf",&(p->x0)) != 1) {
        ImprimirError();
        return 0;
    }
    
    printf("Ingrese la velocidad inicial v0 (m/s): ");
    if (scanf("%lf",&(p->v0))!= 1) {
        ImprimirError();
        return 0;
    }
    
    printf("Ingrese el tiempo maximo de la simulacion tMax (s):  ");
    if (scanf("%lf",&(p->tMax)) != 1 || p->tMax <=0.0) {
        ImprimirError();
        return 0;
    }
    
    printf("Ingrese el diferencial del tiempo que se usara (s): ");
    if (scanf("%lf",&(p->dt)) != 1 || p->dt <=0.0 || p->dt>p->tMax) {
        ImprimirError();
        return 0;
    }
    
    printf("Ingrese el tipo de fuerza que se usara: ");
    printf("1- Contante\n2- Senoidal\n3-Impulso\n");
    if (scanf("%d",&(p->tipoFuerza))!= 1||(p->tipoFuerza < 1 || p->tipoFuerza > 3)) {
        ImprimirError();
        return 0;
    }
    
    printf("Ingrese la fuerza inicial Fo: ");
    if (scanf("%lf",&(p->Fo))!=1 || p->Fo < 0.0) {
        ImprimirError();
        return 0;
    }
    
    if (p->tipoFuerza==2) {
        printf("Ingrese el omega (rad/s): ");
        if (scanf("%lf",&(p->omega))!=1 || p->omega < 0.0) {
            ImprimirError();
            return 0;
        }
    }
    
    if (p->tipoFuerza==3) {
        printf("Ingrese el tiempo que dura el impulso timpulso (s): ");
        if (scanf("%lf",&(p->tImpulso))!=1 || p->tImpulso<=0.0) {
            ImprimirError();
            return 0;
        }
    }
    
    return 1;
}

int validar_parametros (Parametros p) {
    if (p.m <= 0.0 || p.k <= 0.0 || p.c < 0.0) { //c = 0 es el caso sin amortiguamiento
        return 0;
    }
    if (p.tMax <= 0.0 || p.dt <= 0.0 || p.dt > p.tMax) {
        return 0;
    }
    if (p.tipoFuerza < 1 || p.tipoFuerza > 3) {
        return 0;
    }
    if (p.tipoFuerza == 3 && p.tImpulso <= 0.0) { //Un impulso sin duracion no aplica fuerza
        return 0;
    }
    return 1;
}

typedef enum {
    SUBAMORTIGUADO,
    CRITICO,
    SOBREAMORTIGUADO,
}TipoAmortiguamiento;

void clasificar_amortiguamiento (Parametros p) {
     if (p.m <= 0.0 || p.k <= 0.0 || p.c < 0.0) {
        printf("Parametros fisicos invalidos.\n");
        return;
    }
    const double epsilon = 1e-9;
    TipoAmortiguamiento estado;
    double zeta=p.c / (2.0 * sqrt(p.m * p.k));
    
    if ( fabs(zeta - 1.0) <= epsilon) {
        estado = CRITICO;
    } else if (zeta < 1.0) {
        estado = SUBAMORTIGUADO;
    } else {
        estado = SOBREAMORTIGUADO;
    }
    
    switch (estado) {
        case SUBAMORTIGUADO:
            printf("Amortiguamiento: SUBAMORTIGUADO (zeta = %.4f)\n", zeta);
            break;
        case CRITICO:
            printf("Amortiguamiento: CRITICO (zeta = %.4f)\n", zeta);
            break;
        case SOBREAMORTIGUADO:
            printf("Amortiguamiento: SOBREAMORTIGUADO (zeta = %.4f)\n", zeta);
            break;
    }
}