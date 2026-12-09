#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "simulador.h"

void ImprimirError () {
    printf("La entrada es invalida o no se pudo leer");
}

//Se realiza la verificacion de cada parametro
//Lectura manual por consola (la que ya existia)
static int leer_parametros_manual (Parametros *p) {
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
    if (scanf("%lf",&(p->v0)) != 1) {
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

/* ================= LECTURA DESDE ARCHIVO =================
   Formato (un parametro por linea, clave = valor, en cualquier orden).
   Las lineas vacias y lo que siga a '#' se ignoran:

       m = 1
       k = 100
       c = 2
       x0 = 0.1
       v0 = 0
       tMax = 5
       dt = 0.01
       tipoFuerza = 1      # 1 constante, 2 senoidal, 3 impulso
       Fo = 0
       omega = 10          # solo si tipoFuerza = 2
       tImpulso = 0.5      # solo si tipoFuerza = 3
*/

#define N_CLAVES 11

static const char *CLAVES[N_CLAVES] = {
    "m", "k", "c", "x0", "v0", "tMax", "dt", "tipoFuerza", "Fo", "omega", "tImpulso"
};

static double *campo_de_clave (Parametros *p, int i) {
    switch (i) {
        case 0:  return &p->m;
        case 1:  return &p->k;
        case 2:  return &p->c;
        case 3:  return &p->x0;
        case 4:  return &p->v0;
        case 5:  return &p->tMax;
        case 6:  return &p->dt;
        case 8:  return &p->Fo;
        case 9:  return &p->omega;
        case 10: return &p->tImpulso;
        default: return NULL;   //tipoFuerza es int y se maneja aparte
    }
}

static int leer_parametros_archivo (const char *nombre, Parametros *p) {
    FILE *f = fopen(nombre, "r");
    if (f == NULL) {
        printf("No se pudo abrir el archivo \"%s\".\n", nombre);
        return 0;
    }

    int encontrada[N_CLAVES] = {0};
    char linea[256];
    int num_linea = 0;

    p->m = p->k = p->c = p->x0 = p->v0 = p->tMax = p->dt = 0.0;
    p->Fo = p->omega = p->tImpulso = 0.0;
    p->tipoFuerza = 0;

    while (fgets(linea, sizeof(linea), f) != NULL) {
        num_linea++;

        char *comentario = strchr(linea, '#');
        if (comentario != NULL) {
            *comentario = '\0';
        }

        char *igual = strchr(linea, '=');
        char *ini = linea;
        while (isspace((unsigned char)*ini)) ini++;
        if (igual == NULL) {
            if (*ini == '\0') continue;    //linea vacia o solo comentario
            printf("Archivo, linea %d: falta el signo '='.\n", num_linea);
            fclose(f);
            return 0;
        }

        //Se separa la clave (sin espacios) y el valor
        *igual = '\0';
        char *fin = igual - 1;
        while (fin >= ini && isspace((unsigned char)*fin)) { *fin = '\0'; fin--; }

        char *valor = igual + 1;
        char *endp;
        double numero = strtod(valor, &endp);
        if (endp == valor) {
            printf("Archivo, linea %d: el valor de \"%s\" no es un numero.\n", num_linea, ini);
            fclose(f);
            return 0;
        }
        while (isspace((unsigned char)*endp)) endp++;
        if (*endp != '\0') {
            printf("Archivo, linea %d: hay texto extra despues del valor de \"%s\".\n", num_linea, ini);
            fclose(f);
            return 0;
        }

        int idx = -1;
        for (int i = 0; i < N_CLAVES; i++) {
            if (strcmp(ini, CLAVES[i]) == 0) { idx = i; break; }
        }
        if (idx < 0) {
            printf("Archivo, linea %d: parametro desconocido \"%s\".\n", num_linea, ini);
            fclose(f);
            return 0;
        }
        if (encontrada[idx]) {
            printf("Archivo, linea %d: el parametro \"%s\" esta repetido.\n", num_linea, ini);
            fclose(f);
            return 0;
        }
        encontrada[idx] = 1;

        if (idx == 7) {
            if (numero != floor(numero)) {
                printf("Archivo, linea %d: tipoFuerza debe ser entero (1, 2 o 3).\n", num_linea);
                fclose(f);
                return 0;
            }
            p->tipoFuerza = (int)numero;
        } else {
            *campo_de_clave(p, idx) = numero;
        }
    }
    fclose(f);

    //Parametros obligatorios (omega y tImpulso solo segun el tipo de fuerza)
    for (int i = 0; i < 9; i++) {
        if (!encontrada[i]) {
            printf("Archivo: falta el parametro \"%s\".\n", CLAVES[i]);
            return 0;
        }
    }
    if (p->tipoFuerza == 2 && !encontrada[9]) {
        printf("Archivo: falta \"omega\" (obligatorio para fuerza senoidal).\n");
        return 0;
    }
    if (p->tipoFuerza == 3 && !encontrada[10]) {
        printf("Archivo: falta \"tImpulso\" (obligatorio para impulso).\n");
        return 0;
    }
    if (p->tipoFuerza != 2) p->omega = 0.0;
    if (p->tipoFuerza != 3) p->tImpulso = 0.0;

    if (!validar_parametros(*p) || (p->tipoFuerza == 2 && p->omega < 0.0)) {
        printf("Archivo: los valores no son validos (revise m>0, k>0, c>=0, dt>0, dt<=tMax, "
               "tipoFuerza 1-3, omega>=0, tImpulso>0).\n");
        return 0;
    }

    printf("Parametros cargados desde \"%s\".\n", nombre);
    return 1;
}

//Punto de entrada que usa main: pregunta si se carga de archivo o a mano.
//Deja la entrada limpia, asi que main ya no necesita limpiar_entrada().
int leer_parametros (Parametros *p) {
    char nombre[256];

    printf("Archivo de parametros (Enter = ingresar manualmente): ");
    if (fgets(nombre, sizeof(nombre), stdin) == NULL) {
        return 0;
    }
    nombre[strcspn(nombre, "\r\n")] = '\0';

    //Se quitan espacios al inicio y al final
    char *ini = nombre;
    while (isspace((unsigned char)*ini)) ini++;
    char *fin = ini + strlen(ini);
    while (fin > ini && isspace((unsigned char)*(fin - 1))) { fin--; }
    *fin = '\0';

    if (*ini != '\0') {
        return leer_parametros_archivo(ini, p);
    }

    int ok = leer_parametros_manual(p);

    //scanf deja el '\n' pendiente: se descarta aqui
    int c = getchar();
    while (c != '\n' && c != EOF) {
        c = getchar();
    }
    return ok;
}