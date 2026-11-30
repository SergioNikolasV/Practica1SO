#define _POSIX_C_SOURCE 200809L
#include "protocolo.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

char *buscar_en_csv(const char *ruta_csv, const char *consulta);

typedef struct {
    int client_fd;
    char client_ip[INET_ADDRSTRLEN];
    uint16_t client_port;
    const char *ruta_csv;
} ArgsCliente;

static void *atender_cliente(void *arg) {
    ArgsCliente *ctx = (ArgsCliente *)arg;
    int fd = ctx->client_fd;
    const char *ruta_csv = ctx->ruta_csv;

    printf("[Hilo %lu] Cliente conectado desde %s:%u (fd=%d)\n",
           (unsigned long)pthread_self(), ctx->client_ip, ctx->client_port, fd);
    free(ctx);

    while (1) {
        TipoMensaje tipo = 0;
        char *payload = NULL;
        uint32_t len = 0;

        int st = recibir_trama(fd, &tipo, &payload, &len);
        if (st == 0) {
            printf("[Hilo %lu] Desconexion remota limpia (fd=%d)\n",
                   (unsigned long)pthread_self(), fd);
            break;
        }
        if (st < 0) {
            printf("[Hilo %lu] Desconexion inesperada o error de red (fd=%d)\n",
                   (unsigned long)pthread_self(), fd);
            break;
        }

        if (tipo == MSG_SALIR) {
            printf("[Hilo %lu] Cliente solicito terminar conexion (fd=%d)\n",
                   (unsigned long)pthread_self(), fd);
            free(payload);
            break;
        }

        if (tipo == MSG_CONSULTA) {
            printf("[Hilo %lu] Consulta recibida: \"%s\"\n",
                   (unsigned long)pthread_self(), payload);

            char *resp = buscar_en_csv(ruta_csv, payload);
            free(payload);

            if (!resp) {
                const char *err = "ERROR: fallo interno de memoria en el servidor\n";
                enviar_trama(fd, MSG_RESPUESTA, err, (uint32_t)strlen(err));
                break;
            }

            if (enviar_trama(fd, MSG_RESPUESTA, resp, (uint32_t)strlen(resp)) < 0) {
                printf("[Hilo %lu] Error enviando respuesta (fd=%d)\n",
                       (unsigned long)pthread_self(), fd);
                free(resp);
                break;
            }
            free(resp);
        } else {
            free(payload);
            const char *err = "ERROR: tipo de mensaje desconocido\n";
            if (enviar_trama(fd, MSG_RESPUESTA, err, (uint32_t)strlen(err)) < 0) {
                break;
            }
        }
    }

    if (close(fd) < 0) {
        perror("close(client_fd)");
    }
    printf("[Hilo %lu] Socket cerrado y recurso de hilo liberado.\n",
           (unsigned long)pthread_self());
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Uso: %s <puerto> <ruta_csv>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int puerto = atoi(argv[1]);
    const char *ruta_csv = argv[2];
    if (puerto <= 0 || puerto > 65535) {
        fprintf(stderr, "Puerto invalido.\n");
        return EXIT_FAILURE;
    }

    /* Evita que escribir a un socket cerrado mate al proceso con SIGPIPE. */
    signal(SIGPIPE, SIG_IGN);

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        close(server_fd);
        return EXIT_FAILURE;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons((uint16_t)puerto);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(server_fd);
        return EXIT_FAILURE;
    }

    if (listen(server_fd, 16) < 0) {
        perror("listen");
        close(server_fd);
        return EXIT_FAILURE;
    }

    printf("Servidor escuchando en puerto %d usando CSV '%s' (PID=%d)\n",
           puerto, ruta_csv, (int)getpid());

    while (1) {
        struct sockaddr_in cli_addr;
        socklen_t cli_len = sizeof(cli_addr);
        int client_fd = accept(server_fd, (struct sockaddr *)&cli_addr, &cli_len);
        if (client_fd < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("accept");
            continue;
        }

        ArgsCliente *ctx = malloc(sizeof(*ctx));
        if (!ctx) {
            perror("malloc");
            close(client_fd);
            continue;
        }
        ctx->client_fd = client_fd;
        ctx->ruta_csv = ruta_csv;
        ctx->client_port = ntohs(cli_addr.sin_port);
        if (!inet_ntop(AF_INET, &cli_addr.sin_addr, ctx->client_ip, sizeof(ctx->client_ip))) {
            snprintf(ctx->client_ip, sizeof(ctx->client_ip), "desconocida");
        }

        pthread_t tid;
        int rc = pthread_create(&tid, NULL, atender_cliente, ctx);
        if (rc != 0) {
            fprintf(stderr, "Error en pthread_create: %s\n", strerror(rc));
            close(client_fd);
            free(ctx);
            continue;
        }

        rc = pthread_detach(tid);
        if (rc != 0) {
            fprintf(stderr, "Advertencia en pthread_detach: %s\n", strerror(rc));
        }
    }

    close(server_fd);
    return EXIT_SUCCESS;
}