/* ==============================================================================
 * Modulo: main.c
 * Proyecto Unidad 4: Estacion de monitoreo (Programacion Hibrida C + MASM)
 * Asignatura: Lenguajes de Interfaz (SCC-1014) - TecNM Campus Culiacan
 * ============================================================================== */

#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <windows.h>

 /* Declaracion de procedimientos externos en MASM (convencion STDCALL) */
extern void __stdcall InicializarConsola(void);
extern void __stdcall MostrarEstadoConsola(const char* pMensaje, unsigned int atributoColor);
extern int  __stdcall DetectarNuevaUnidad(unsigned int prevMask, unsigned int currMask);
extern int  __stdcall UnidadSigueConectada(unsigned int currMask, unsigned int bitIndex);

/* Atributos de color Irvine32: Atributo = letra + (fondo * 16) */
#define COLOR_ESPERA    0x07  /* Gris claro (7) sobre negro (0)  */
#define COLOR_DETECTADA 0x03  /* Cian (3) sobre negro (0)        */
#define COLOR_LEYENDO   0x1F  /* Blanco (15) sobre azul (1)      */
#define COLOR_EXITO     0x0A  /* Verde claro (10) sobre negro (0)*/
#define COLOR_ERROR     0x0C  /* Rojo claro (12) sobre negro (0) */

static void limpiarTexto(char* cadena) {
    size_t len = strlen(cadena);
    while (len > 0 && (cadena[len - 1] == '\r' || cadena[len - 1] == '\n' ||
        cadena[len - 1] == ' ' || cadena[len - 1] == '\t')) {
        cadena[--len] = '\0';
    }
}

static int leerPerfilIni(const char* rutaIni, char* sitio, size_t tamSitio, int* intervaloMs) {
    FILE* fIni = fopen(rutaIni, "r");
    char linea[256];

    if (fIni == NULL) {
        return 0; /* La unidad no tiene sensor.ini */
    }

    strncpy(sitio, "Sin_Sitio", tamSitio - 1);
    sitio[tamSitio - 1] = '\0';
    *intervaloMs = 2000;

    while (fgets(linea, sizeof(linea), fIni) != NULL) {
        char* p = linea;
        while (*p == ' ' || *p == '\t') {
            p++;
        }
        limpiarTexto(p);

        if (_strnicmp(p, "SITIO=", 6) == 0) {
            strncpy(sitio, p + 6, tamSitio - 1);
            sitio[tamSitio - 1] = '\0';
            limpiarTexto(sitio);
        }
        else if (_strnicmp(p, "INTERVALO_MS=", 13) == 0) {
            int val = atoi(p + 13);
            if (val > 0) {
                *intervaloMs = val;
            }
        }
    }

    fclose(fIni);
    return 1;
}

static void esperarRetiroUsb(int bitUnidad, unsigned int* prevMask) {
    unsigned int currMask;
    do {
        Sleep(300);
        currMask = GetLogicalDrives();
        *prevMask = currMask;
    } while (UnidadSigueConectada(currMask, bitUnidad) == 1);
}

int main(void) {
    unsigned int prevMask = GetLogicalDrives();
    unsigned int currMask = 0;

    InicializarConsola();

    while (1) {
        /* Etapa 1: Esperar memoria USB */
        MostrarEstadoConsola("Esperando memoria USB...", COLOR_ESPERA);

        int bitDetectado = -1;
        char letraUnidad = '\0';
        char rutaIni[32], rutaCsv[32], rutaRes[32];
        char sitio[64];
        int intervaloMs = 2000;

        /* Sondeo periodico de unidades logicas */
        while (1) {
            Sleep(300);
            currMask = GetLogicalDrives();
            bitDetectado = DetectarNuevaUnidad(prevMask, currMask);
            prevMask = currMask;

            if (bitDetectado >= 0) {
                letraUnidad = (char)('A' + bitDetectado);
                sprintf(rutaIni, "%c:\\sensor.ini", letraUnidad);

                /* Etapa 2: Validar si la unidad contiene sensor.ini */
                if (leerPerfilIni(rutaIni, sitio, sizeof(sitio), &intervaloMs)) {
                    break;
                }
            }
        }

        /* Mostrar deteccion en cian sobre negro */
        char mensajeEstado[160];
        sprintf(mensajeEstado, "USB detectada: %s", sitio);
        MostrarEstadoConsola(mensajeEstado, COLOR_DETECTADA);
        Sleep(1200);

        /* Etapa 3: Abrir lecturas.csv */
        MostrarEstadoConsola("Leyendo archivo...", COLOR_LEYENDO);
        Sleep(1200); /* Pausa para que el estado sea visible en demostracion */

        sprintf(rutaCsv, "%c:\\lecturas.csv", letraUnidad);
        sprintf(rutaRes, "%c:\\resultados.csv", letraUnidad);

        FILE* fCsv = fopen(rutaCsv, "r");
        if (fCsv == NULL) {
            MostrarEstadoConsola("Error al abrir lecturas.csv", COLOR_ERROR);
            esperarRetiroUsb(bitDetectado, &prevMask);
            continue;
        }

        FILE* fRes = fopen(rutaRes, "w");
        if (fRes == NULL) {
            fclose(fCsv);
            MostrarEstadoConsola("Error al escribir resultados.csv", COLOR_ERROR);
            esperarRetiroUsb(bitDetectado, &prevMask);
            continue;
        }

        /* Escribir encabezado en resultados.csv */
        if (fprintf(fRes, "sitio,numero,temperatura_c\n") < 0) {
            fclose(fCsv);
            fclose(fRes);
            MostrarEstadoConsola("Error al escribir resultados.csv", COLOR_ERROR);
            esperarRetiroUsb(bitDetectado, &prevMask);
            continue;
        }

        char lineaCsv[128];
        int encabezadoOmitido = 0;
        int numeroLectura = 0;
        int errorEscritura = 0;

        /* Etapa 4: Leer temperaturas en orden y mostrar una por intervalo */
        while (fgets(lineaCsv, sizeof(lineaCsv), fCsv) != NULL) {
            char* p = lineaCsv;
            while (*p == ' ' || *p == '\t') {
                p++;
            }
            limpiarTexto(p);

            if (p[0] == '\0') {
                continue; /* Ignorar lineas en blanco */
            }

            if (!encabezadoOmitido) {
                encabezadoOmitido = 1; /* Omitir fila 'temperatura_c' */
                continue;
            }

            numeroLectura++;
            sprintf(mensajeEstado, "Lectura %d: %s C", numeroLectura, p);
            MostrarEstadoConsola(mensajeEstado, COLOR_EXITO);

            if (fprintf(fRes, "%s,%d,%s\n", sitio, numeroLectura, p) < 0) {
                errorEscritura = 1;
                break;
            }

            Sleep((DWORD)intervaloMs);
        }

        fclose(fCsv);
        if (fclose(fRes) != 0 || errorEscritura) {
            MostrarEstadoConsola("Error al escribir resultados.csv", COLOR_ERROR);
            esperarRetiroUsb(bitDetectado, &prevMask);
            continue;
        }

        /* Etapa 5 y 6: Guardar, finalizar y esperar retiro fisico */
        MostrarEstadoConsola("Proceso terminado. Puede retirar la USB.", COLOR_EXITO);
        esperarRetiroUsb(bitDetectado, &prevMask);
    }

    return 0;
}