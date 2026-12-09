#include <stdio.h>
#include <math.h>
#include "raylib.h"
#include "simulador.h"

/*
 * Modulo de graficos (raylib)
 *
 * Datos que recibe (todos salen de otros modulos):
 *   - resultados        -> arreglo de Estado llenado por runge_kutta4()    (integrador.c)
 *   - total_pasos       -> cantidad de datos validos del arreglo, tambien  (integrador.c)
 *                          lo entrega runge_kutta4()
 *   - x_max             -> desplazamiento absoluto maximo, lo entrega       (estadisticas.c)
 *                          calcular_estadisticas()
 *   - t_estabilizacion  -> tiempo en que la respuesta queda dentro del 5%,  (estadisticas.c)
 *                          tambien lo entrega calcular_estadisticas()
 *
 * Controles: tecla V = mostrar/ocultar la velocidad, ESC = cerrar la ventana.
 */

#define ANCHO       1100
#define ALTO         680
#define MARGEN_IZQ    95
#define MARGEN_DER    40
#define MARGEN_SUP    75
#define MARGEN_INF    70
#define SEPARACION    55   // espacio entre paneles cuando se muestran los dos

static const Color COLOR_POSICION  = {  31, 119, 180, 255 };
static const Color COLOR_VELOCIDAD = { 230, 120,  20, 255 };
static const Color COLOR_REJILLA   = { 225, 225, 225, 255 };
static const Color COLOR_EJES      = {  60,  60,  60, 255 };
static const Color COLOR_MARCA     = { 120, 120, 120, 255 };

// Elige un paso "redondo" (1, 2, 5 x 10^n) para las marcas de los ejes
static double paso_marcas(double rango, int divisiones) {
    double bruto = rango / divisiones;
    double potencia = pow(10.0, floor(log10(bruto)));
    double f = bruto / potencia;
    double bonito;
    if (f < 1.5)      bonito = 1.0;
    else if (f < 3.0) bonito = 2.0;
    else if (f < 7.0) bonito = 5.0;
    else              bonito = 10.0;
    return bonito * potencia;
}

static double valor(const Estado *e, int usar_velocidad) {
    return usar_velocidad ? e->velocidadActual : e->posicionActual;
}

static void linea_punteada(Vector2 a, Vector2 b, Color c) {
    double largo = sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y));
    int trozos = (int)(largo / 10.0);
    for (int i = 0; i < trozos; i += 2) {
        Vector2 p = { a.x + (b.x - a.x) * i / trozos,       a.y + (b.y - a.y) * i / trozos };
        Vector2 q = { a.x + (b.x - a.x) * (i + 1) / trozos, a.y + (b.y - a.y) * (i + 1) / trozos };
        DrawLineV(p, q, c);
    }
}

/*
 * Dibuja un panel completo (ejes, rejilla y curva).
 * usar_velocidad = 0 -> grafica la posicion, 1 -> grafica la velocidad
 */
static void dibujar_panel(Rectangle area, const Estado *res, int n,
                          int usar_velocidad, double x_max, double t_est,
                          const char *titulo, const char *eje_y, Color color) {
    double t_fin = res[n - 1].tiempoActual;
    if (t_fin <= 0.0) t_fin = 1.0;

    // Rango vertical: se incluye siempre el cero y se ignoran valores no validos (NaN/inf)
    double ymin = 0.0, ymax = 0.0;
    for (int i = 0; i < n; i++) {
        double y = valor(&res[i], usar_velocidad);
        if (!isfinite(y)) continue;
        if (y < ymin) ymin = y;
        if (y > ymax) ymax = y;
    }
    if (ymax - ymin < 1e-12) { ymin = -1.0; ymax = 1.0; }  // sistema que nunca se mueve
    double margen = (ymax - ymin) * 0.08;
    ymin -= margen;
    ymax += margen;

    // Conversion de (tiempo, valor) a pixeles
    #define PX(T_) ((float)(area.x + (T_) / t_fin * area.width))
    #define PY(Y_) ((float)(area.y + area.height - ((Y_) - ymin) / (ymax - ymin) * area.height))

    DrawRectangleRec(area, WHITE);

    // Rejilla y marcas del eje Y
    double paso_y = paso_marcas(ymax - ymin, 6);
    for (double y = ceil(ymin / paso_y) * paso_y; y <= ymax; y += paso_y) {
        float py = PY(y);
        DrawLineV((Vector2){ area.x, py }, (Vector2){ area.x + area.width, py }, COLOR_REJILLA);
        const char *txt = TextFormat("%.3g", fabs(y) < paso_y * 1e-6 ? 0.0 : y);
        DrawText(txt, (int)area.x - 8 - MeasureText(txt, 14), (int)py - 7, 14, COLOR_MARCA);
    }

    // Rejilla y marcas del eje X
    double paso_x = paso_marcas(t_fin, 10);
    for (double t = 0.0; t <= t_fin * 1.0000001; t += paso_x) {
        float px = PX(t);
        DrawLineV((Vector2){ px, area.y }, (Vector2){ px, area.y + area.height }, COLOR_REJILLA);
        const char *txt = TextFormat("%.3g", t);
        DrawText(txt, (int)px - MeasureText(txt, 14) / 2, (int)(area.y + area.height) + 6, 14, COLOR_MARCA);
    }

    // Eje del cero (linea de equilibrio)
    DrawLineEx((Vector2){ area.x, PY(0.0) }, (Vector2){ area.x + area.width, PY(0.0) }, 1.5f, COLOR_EJES);

    // Solo en la grafica de posicion: banda del 5% y tiempo de estabilizacion
    if (!usar_velocidad && x_max > 0.0) {
        double banda = 0.05 * x_max;
        Color gris = { 150, 150, 150, 255 };
        linea_punteada((Vector2){ area.x, PY(banda) },  (Vector2){ area.x + area.width, PY(banda) },  gris);
        linea_punteada((Vector2){ area.x, PY(-banda) }, (Vector2){ area.x + area.width, PY(-banda) }, gris);

        if (t_est > 0.0 && t_est <= t_fin) {
            Color verde = { 40, 150, 70, 255 };
            DrawLineEx((Vector2){ PX(t_est), area.y }, (Vector2){ PX(t_est), area.y + area.height }, 1.5f, verde);
            const char *txt = TextFormat("t estab. = %.3g s", t_est);
            int ancho_txt = MeasureText(txt, 14);
            int x_txt = (int)PX(t_est) + 6;
            if (x_txt + ancho_txt > area.x + area.width)   // si no cabe a la derecha, va a la izquierda
                x_txt = (int)PX(t_est) - 6 - ancho_txt;
            DrawText(txt, x_txt, (int)area.y + 6, 14, verde);
        }
    }

    // Curva: si hay muchisimos puntos se saltan algunos para no dibujar mas de ~2 por pixel
    int salto = (int)(n / (area.width * 2.0));
    if (salto < 1) salto = 1;
    BeginScissorMode((int)area.x, (int)area.y, (int)area.width + 1, (int)area.height + 1);
    int anterior = 0;
    for (int i = salto; ; i += salto) {
        if (i >= n - 1) i = n - 1;
        double y0 = valor(&res[anterior], usar_velocidad);
        double y1 = valor(&res[i], usar_velocidad);
        if (isfinite(y0) && isfinite(y1)) {
            DrawLineEx((Vector2){ PX(res[anterior].tiempoActual), PY(y0) },
                       (Vector2){ PX(res[i].tiempoActual), PY(y1) }, 2.0f, color);
        }
        anterior = i;
        if (i == n - 1) break;
    }
    EndScissorMode();

    // Marco, titulo y nombre del eje Y (rotado)
    DrawRectangleLinesEx(area, 1.5f, COLOR_EJES);
    DrawText(titulo, (int)area.x, (int)area.y - 24, 18, COLOR_EJES);
    DrawTextPro(GetFontDefault(), eje_y, (Vector2){ area.x - 68, area.y + area.height / 2 + MeasureText(eje_y, 16) / 2 },
                (Vector2){ 0, 0 }, -90.0f, 16, 1.6f, COLOR_EJES);

    #undef PX
    #undef PY
}

int graficar_raylib(const char *nombre_png, Estado *resultados, int total_pasos, int con_velocidad) {
    if (resultados == NULL || total_pasos < 2) {
        printf("No hay datos suficientes para graficar.\n");
        return 0;
    }

    // Los datos que necesita el grafico se calculan aqui a partir de los resultados
    double x_max = 0.0, t_estabilizacion = 0.0;
    calcular_estadisticas(resultados, total_pasos, &x_max, &t_estabilizacion);

    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(ANCHO, ALTO, "Simulador de vibraciones mecanicas");
    SetTargetFPS(60);

    int guardar_png = (nombre_png != NULL && nombre_png[0] != '\0');
    int mostrar_velocidad = con_velocidad ? 1 : 0;
    double t_fin = resultados[total_pasos - 1].tiempoActual;
    if (t_fin <= 0.0) t_fin = 1.0;

    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_V)) mostrar_velocidad = !mostrar_velocidad;

        // Zona disponible para graficar
        float x = MARGEN_IZQ, ancho = ANCHO - MARGEN_IZQ - MARGEN_DER;
        float y = MARGEN_SUP, alto_total = ALTO - MARGEN_SUP - MARGEN_INF;
        Rectangle panel_pos, panel_vel = { 0 };
        if (mostrar_velocidad) {
            float alto = (alto_total - SEPARACION) / 2.0f;
            panel_pos = (Rectangle){ x, y, ancho, alto };
            panel_vel = (Rectangle){ x, y + alto + SEPARACION, ancho, alto };
        } else {
            panel_pos = (Rectangle){ x, y, ancho, alto_total };
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);

        DrawText("Respuesta del sistema masa-resorte-amortiguador", MARGEN_IZQ, 18, 24, COLOR_EJES);

        dibujar_panel(panel_pos, resultados, total_pasos, 0, x_max, t_estabilizacion,
                      "Desplazamiento vs tiempo", "x (m)", COLOR_POSICION);
        Rectangle ultimo = panel_pos;
        if (mostrar_velocidad) {
            dibujar_panel(panel_vel, resultados, total_pasos, 1, x_max, t_estabilizacion,
                          "Velocidad vs tiempo", "v (m/s)", COLOR_VELOCIDAD);
            ultimo = panel_vel;
        }

        const char *txt_t = "Tiempo (s)";
        DrawText(txt_t, (int)(ultimo.x + ultimo.width / 2) - MeasureText(txt_t, 16) / 2,
                 (int)(ultimo.y + ultimo.height) + 28, 16, COLOR_EJES);

        // Lectura del punto bajo el mouse
        Vector2 m = GetMousePosition();
        Rectangle zona = { x, y, ancho, mostrar_velocidad ? panel_vel.y + panel_vel.height - y : alto_total };
        if (CheckCollisionPointRec(m, zona)) {
            int i = (int)round((m.x - x) / ancho * (total_pasos - 1));
            if (i < 0) i = 0;
            if (i > total_pasos - 1) i = total_pasos - 1;
            DrawLineV((Vector2){ m.x, zona.y }, (Vector2){ m.x, zona.y + zona.height }, (Color){ 0, 0, 0, 70 });
            DrawText(TextFormat("t = %.4f s   x = %.4f m   v = %.4f m/s",
                                resultados[i].tiempoActual, resultados[i].posicionActual, resultados[i].velocidadActual),
                     MARGEN_IZQ, ALTO - 24, 16, COLOR_EJES);
        } else {
            DrawText(TextFormat("Desplazamiento maximo: %.4f m", x_max), MARGEN_IZQ, ALTO - 24, 16, COLOR_EJES);
        }
        DrawText("[V] velocidad   [ESC] cerrar", ANCHO - MARGEN_DER - MeasureText("[V] velocidad   [ESC] cerrar", 16),
                 ALTO - 24, 16, COLOR_MARCA);

        EndDrawing();

        // Se guarda la imagen despues de dibujar el primer cuadro
        if (guardar_png) {
            Image img = LoadImageFromScreen();
            if (ExportImage(img, nombre_png)) {
                printf("Grafica guardada en \"%s\".\n", nombre_png);
            } else {
                printf("No se pudo guardar la imagen \"%s\".\n", nombre_png);
            }
            UnloadImage(img);
            guardar_png = 0;
        }
    }

    CloseWindow();
    return 1;
}