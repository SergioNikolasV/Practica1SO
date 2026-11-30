#define _POSIX_C_SOURCE 200809L
#include "protocolo.h"

#include <arpa/inet.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static void leer_linea(const char *prompt, char *buf, size_t tam) {
    printf("%s", prompt);
    fflush(stdout);
    if (!fgets(buf, (int)tam, stdin)) {
        buf[0] = '\0';
        return;
    }
    size_t len = strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
        buf[--len] = '\0';
    }
}

static int conectar_servidor(const char *host, const char *puerto) {
    struct addrinfo hints, *res = NULL, *rp;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    int gai = getaddrinfo(host, puerto, &hints, &res);
    if (gai != 0) {
        fprintf(stderr, "Error resolviendo host '%s': %s\n", host, gai_strerror(gai));
        return -1;
    }

    int fd = -1;
    for (rp = res; rp != NULL; rp = rp->ai_next) {
        fd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (fd < 0) {
            continue;
        }
        if (connect(fd, rp->ai_addr, rp->ai_addrlen) == 0) {
            break;
        }
        close(fd);
        fd = -1;
    }

    freeaddrinfo(res);
    return fd;
}

int main(int argc, char *argv[]) {
    char host[128];
    char puerto[16];

    if (argc >= 3) {
        snprintf(host, sizeof(host), "%s", argv[1]);
        snprintf(puerto, sizeof(puerto), "%s", argv[2]);
    } else {
        leer_linea("IP o nombre del servidor: ", host, sizeof(host));
        leer_linea("Puerto del servidor: ", puerto, sizeof(puerto));
    }

    int sock_fd = conectar_servidor(host, puerto);
    if (sock_fd < 0) {
        fprintf(stderr, "No se pudo conectar a %s:%s\n", host, puerto);
        return EXIT_FAILURE;
    }

    printf("Conectado a %s:%s (PID=%d)\n", host, puerto, (int)getpid());

    int ejecutando = 1;
    while (ejecutando) {
        printf("\n=== Menu de Consulta - Dataset Spotify ===\n");
        printf("1. Buscar por genero (genre: edm, country, latin, hiphop, rock...)\n");
        printf("2. Buscar por sello (label_tier: independent, indie_label, major)\n");
        printf("3. Buscar hits o no hits (is_hit: 1 o 0)\n");
        printf("4. Buscar por tempo minimo (min_tempo: ej. 120, 140)\n");
        printf("5. Salir\n");

        char opcion[16];
        leer_linea("Seleccione una opcion: ", opcion, sizeof(opcion));

        const char *criterio = NULL;
        const char *prompt_valor = NULL;

        if (strcmp(opcion, "1") == 0) {
            criterio = "genre";
            prompt_valor = "Ingrese el genero (genre): ";
        } else if (strcmp(opcion, "2") == 0) {
            criterio = "label_tier";
            prompt_valor = "Ingrese el nivel de sello (label_tier): ";
        } else if (strcmp(opcion, "3") == 0) {
            criterio = "is_hit";
            prompt_valor = "Ingrese 1 para hit o 0 para no hit (is_hit): ";
        } else if (strcmp(opcion, "4") == 0) {
            criterio = "min_tempo";
            prompt_valor = "Ingrese el BPM minimo (min_tempo): ";
        } else if (strcmp(opcion, "5") == 0) {
            enviar_trama(sock_fd, MSG_SALIR, "", 0);
            ejecutando = 0;
            continue;
        } else {
            printf("Opcion no valida.\n");
            continue;
        }

        char valor[200];
        leer_linea(prompt_valor, valor, sizeof(valor));

        if (valor[0] == '\0') {
            printf("El valor de busqueda no puede estar vacio.\n");
            continue;
        }

        char consulta[256];
        snprintf(consulta, sizeof(consulta), "%s|%s", criterio, valor);

        if (enviar_trama(sock_fd, MSG_CONSULTA, consulta, (uint32_t)strlen(consulta)) < 0) {
            fprintf(stderr, "Error enviando la consulta al servidor.\n");
            break;
        }

        TipoMensaje tipo_resp = 0;
        char *resp_payload = NULL;
        uint32_t resp_len = 0;
        int st = recibir_trama(sock_fd, &tipo_resp, &resp_payload, &resp_len);
        if (st <= 0) {
            fprintf(stderr, "Conexion cerrada o error al recibir respuesta.\n");
            break;
        }

        if (tipo_resp == MSG_RESPUESTA) {
            printf("\n--- Resultados ---\n%s", resp_payload);
        }
        free(resp_payload);
    }

    if (close(sock_fd) < 0) {
        perror("close");
    }
    printf("Conexion finalizada.\n");
    return EXIT_SUCCESS;
}