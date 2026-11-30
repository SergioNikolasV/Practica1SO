#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Índices 0-based según el encabezado del CSV:
 * 0: track_id, 1: genre, 2: energy, 3: valence, 4: danceability,
 * 5: acousticness, 6: instrumentalness, 7: tempo_bpm, 8: song_length_sec,
 * 9: label_tier, 10: marketing_budget, 11: playlist_adds_first_month,
 * 12: editorial_playlist, 13: tiktok_virality,
 * 14: artist_prior_monthly_listeners, 15: featured_artist,
 * 16: first_month_streams, 17: halflife_days, 18: streams_3yr,
 * 19: slow_burner, 20: is_hit
 */
static int obtener_columna_csv(const char *linea, int col_buscada, char *salida, size_t tam_salida) {
    int col_actual = 0;
    const char *p = linea;

    while (*p != '\0') {
        const char *fin = strchr(p, ',');
        size_t len = fin ? (size_t)(fin - p) : strlen(p);

        if (col_actual == col_buscada) {
            if (len >= tam_salida) {
                len = tam_salida - 1;
            }
            memcpy(salida, p, len);
            salida[len] = '\0';
            return 0;
        }

        if (!fin) {
            break;
        }
        p = fin + 1;
        col_actual++;
    }
    return -1;
}

static int coincide_fila(const char *linea, const char *criterio, const char *valor) {
    char campo[256];

    if (strcmp(criterio, "genre") == 0) {
        if (obtener_columna_csv(linea, 1, campo, sizeof(campo)) == 0) {
            return strcmp(campo, valor) == 0;
        }
    } else if (strcmp(criterio, "label_tier") == 0) {
        if (obtener_columna_csv(linea, 9, campo, sizeof(campo)) == 0) {
            return strcmp(campo, valor) == 0;
        }
    } else if (strcmp(criterio, "is_hit") == 0) {
        if (obtener_columna_csv(linea, 20, campo, sizeof(campo)) == 0) {
            return strcmp(campo, valor) == 0;
        }
    } else if (strcmp(criterio, "min_tempo") == 0) {
        if (obtener_columna_csv(linea, 7, campo, sizeof(campo)) == 0) {
            int bpm_fila = atoi(campo);
            int bpm_min = atoi(valor);
            return bpm_fila >= bpm_min;
        }
    }
    return 0;
}

char *buscar_en_csv(const char *ruta_csv, const char *consulta) {
    char *copia = strdup(consulta);
    if (!copia) {
        return NULL;
    }

    char *sep = strchr(copia, '|');
    if (!sep) {
        free(copia);
        return strdup("ERROR: formato invalido (use criterio|valor)\n");
    }
    *sep = '\0';
    const char *criterio = copia;
    const char *valor = sep + 1;

    if (strcmp(criterio, "genre") != 0 &&
        strcmp(criterio, "label_tier") != 0 &&
        strcmp(criterio, "is_hit") != 0 &&
        strcmp(criterio, "min_tempo") != 0) {
        free(copia);
        return strdup("ERROR: criterio no soportado (genre, label_tier, is_hit, min_tempo)\n");
    }

    FILE *fp = fopen(ruta_csv, "r");
    if (!fp) {
        free(copia);
        return strdup("ERROR: no se pudo abrir el CSV en el servidor\n");
    }

    size_t cap = 2048;
    size_t usado = 0;
    char *resultado = malloc(cap);
    if (!resultado) {
        fclose(fp);
        free(copia);
        return NULL;
    }
    resultado[0] = '\0';

    char *linea = NULL;
    size_t cap_linea = 0;
    ssize_t leidos;
    int num_linea = 0;
    int coincidencias = 0;

    while ((leidos = getline(&linea, &cap_linea, fp)) != -1) {
        num_linea++;
        while (leidos > 0 && (linea[leidos - 1] == '\n' || linea[leidos - 1] == '\r')) {
            linea[--leidos] = '\0';
        }
        if (num_linea == 1) {
            continue; /* Saltar encabezado */
        }

        if (coincide_fila(linea, criterio, valor)) {
            coincidencias++;
            size_t req = (size_t)leidos + 2;
            if (usado + req + 1 > cap) {
                while (usado + req + 1 > cap) {
                    cap *= 2;
                }
                char *nuevo = realloc(resultado, cap);
                if (!nuevo) {
                    free(linea);
                    fclose(fp);
                    free(copia);
                    free(resultado);
                    return NULL;
                }
                resultado = nuevo;
            }
            memcpy(resultado + usado, linea, (size_t)leidos);
            usado += (size_t)leidos;
            resultado[usado++] = '\n';
            resultado[usado] = '\0';
        }
    }

    free(linea);
    fclose(fp);
    free(copia);

    if (coincidencias == 0) {
        free(resultado);
        return strdup("SIN_RESULTADOS: no se encontraron canciones con ese criterio.\n");
    }

    return resultado;
}