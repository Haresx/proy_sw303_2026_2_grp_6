#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "simulador.h"




int leer_linea (char *buffer, int tam){ //Lee una linea completa de la consola (evita que quede basura en la entrada)
    if(fgets(buffer, tam, stdin) == NULL){
        return 0;   //EOF o error de lectura
    }
    buffer[strcspn(buffer, "\n")] = '\0';
    return 1;
}


void limpiar_entrada (){ //Descarta lo que haya quedado en stdin despues de un scanf
    int c = getchar();
    while(c != '\n' && c != EOF){
        c = getchar();
    }
}

int leer_opcion (){
    char linea[64];
    int opcion;

    if(!leer_linea(linea, sizeof(linea))){
        return 0;   //Si se cierra la entrada, se sale del programa
    }
    if(sscanf(linea, "%d", &opcion) != 1){
        return -1;  //Opcion invalida
    }
    return opcion;
}

void mostrar_menu (int configurado, int simulado){
    const char *estado_config;
    const char *estado_sim;

    if(configurado){
        estado_config = "[listo]";
    } else {
        estado_config = "[pendiente]";
    }

    if(simulado){
        estado_sim = "[listo]";
    } else {
        estado_sim = "[pendiente]";
    }

    printf("\n========== SIMULADOR DE VIBRACIONES MECANICAS ==========\n");
    printf("1. Configurar parametros          %s\n", estado_config);
    printf("2. Simular movimiento             %s\n", estado_sim);
    printf("3. Visualizar resultados\n");
    printf("4. Exportar resultados a CSV\n");
    printf("0. Salir\n");
    printf("=========================================================\n");
    printf("Opcion: ");
}

void mostrar_resumen (Estado *resultados, int total_pasos, double x_max, double t_est){
    printf("\n------------------- RESULTADOS -------------------\n");
    printf("Pasos calculados          : %d\n", total_pasos);
    printf("Desplazamiento maximo     : %.4f m\n", x_max);
    if(t_est < 0.0){
        printf("Tiempo de estabilizacion  : No se estabiliza en el tiempo simulado (tolerancia 5%%)\n");
    } else {
        printf("Tiempo de estabilizacion  : %.4f s (tolerancia 5%%)\n", t_est);
    }

    //Se muestran como maximo ~10 filas repartidas a lo largo de la simulacion
    int salto = total_pasos / 10;
    if(salto < 1){
        salto = 1;
    }

    printf("\n%-12s %-14s %-14s\n", "Tiempo (s)", "Posicion (m)", "Velocidad (m/s)");
    for(int i=0; i<total_pasos; i+=salto){
        printf("%-12.4f %-14.4f %-14.4f\n", resultados[i].tiempoActual,
               resultados[i].posicionActual, resultados[i].velocidadActual);
    }

    //Siempre se imprime el ultimo estado
    if((total_pasos - 1) % salto != 0){
        printf("%-12.4f %-14.4f %-14.4f\n", resultados[total_pasos-1].tiempoActual,
               resultados[total_pasos-1].posicionActual, resultados[total_pasos-1].velocidadActual);
    }
    printf("--------------------------------------------------\n");
}

#ifdef USAR_RAYLIB
void abrir_grafica (Estado *resultados, int total_pasos){
    char resp[16];
    char png[128];

    printf("Desea abrir la grafica? (s/n): ");
    if(!leer_linea(resp, sizeof(resp))){
        return;
    }
    if(resp[0] != 's' && resp[0] != 'S'){
        return;
    }

    printf("Nombre del PNG para guardarla (Enter = no guardar): ");
    if(!leer_linea(png, sizeof(png))){
        png[0] = '\0';
    }

    //nombre_png = NULL -> no se guarda imagen
    //con_velocidad = 0 -> inicia solo con la posicion (la tecla V agrega la velocidad)
    int exito;
    if(png[0] == '\0'){
        exito = graficar_raylib(NULL, resultados, total_pasos, 0);
    } else {
        exito = graficar_raylib(png, resultados, total_pasos, 0);
    }

    if(!exito){
        printf("No se pudo abrir la grafica.\n");
    }
}
#endif

int main (){
    Parametros p= {0};
    Estado *resultados = NULL;
    int total_pasos = 0;
    double x_max = 0.0;
    double t_estabilizacion = 0.0;
    int configurado = 0;    //1 si ya se ingresaron parametros validos
    int simulado = 0;       //1 si ya hay resultados en memoria
    int opcion;

    do{
        mostrar_menu(configurado, simulado);
        opcion = leer_opcion();

        switch(opcion){
            case 1:   //CU-01: Configurar parametros
                //Si se reconfigura, los resultados anteriores ya no corresponden
                free(resultados);
                resultados = NULL;
                total_pasos = 0;
                simulado = 0;

                if(leer_parametros(&p)){
                    configurado = 1;
                    printf("\nParametros registrados correctamente.\n");
                    clasificar_amortiguamiento(p);
                } else {
                    configurado = 0;
                    printf("\nNo se pudo configurar. Intente nuevamente.\n");
                }
                limpiar_entrada();  //scanf deja el '\n' en el buffer
                break;

            case 2:   //CU-02: Simular movimiento
                if(!configurado){
                    printf("\nPrimero debe configurar los parametros (opcion 1).\n");
                    break;
                }

                free(resultados);
                resultados = ejecutar_simulacion(p, &total_pasos);
                if(resultados == NULL){
                    printf("\nLa simulacion no se pudo realizar.\n");
                    simulado = 0;
                    break;
                }

                calcular_estadisticas(resultados, total_pasos, &x_max, &t_estabilizacion);
                simulado = 1;
                printf("\nSimulacion completada (%d pasos).\n", total_pasos);
                clasificar_amortiguamiento(p);
                break;

            case 3:   //CU-03: Visualizar resultados
                if(!simulado){
                    printf("\nPrimero debe simular el movimiento (opcion 2).\n");
                    break;
                }

                mostrar_resumen(resultados, total_pasos, x_max, t_estabilizacion);
#ifdef USAR_RAYLIB
                abrir_grafica(resultados, total_pasos);
#endif
                break;

            case 4:   //CU-04: Exportar a CSV
                if(!simulado){
                    printf("\nPrimero debe simular el movimiento (opcion 2).\n");
                    break;
                }

                char nombre[128];
                printf("\nNombre del archivo (Enter = resultados.csv): ");
                if(!leer_linea(nombre, sizeof(nombre)) || nombre[0] == '\0'){
                    strcpy(nombre, "resultados.csv");
                }

                if(generar_csv(nombre, resultados, total_pasos)){
                    printf("Datos guardados en \"%s\".\n", nombre);
                } else {
                    printf("No se pudo guardar el archivo.\n");
                }
                break;

            case 0:
                printf("\nSaliendo del simulador...\n");
                break;

            default:
                printf("\nOpcion invalida.\n");
                break;
        }
    } while(opcion != 0);

    free(resultados);
    return 0;
}