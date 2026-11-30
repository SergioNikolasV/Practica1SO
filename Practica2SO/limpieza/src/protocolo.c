#include "protocolo.h"

#include <arpa/inet.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>

#define MAX_PAYLOAD_BYTES (1024 * 1024)

int enviar_todo(int fd, const void *buf, size_t len) {
    const uint8_t *ptr = (const uint8_t *)buf;
    size_t restantes = len;

    while (restantes > 0) {
        ssize_t n = send(fd, ptr, restantes, MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (n == 0) {
            return -1;
        }
        ptr += (size_t)n;
        restantes -= (size_t)n;
    }
    return 0;
}

int recibir_todo(int fd, void *buf, size_t len) {
    uint8_t *ptr = (uint8_t *)buf;
    size_t restantes = len;

    while (restantes > 0) {
        ssize_t n = recv(fd, ptr, restantes, 0);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (n == 0) {
            if (restantes == len) {
                return 0;
            }
            return -1;
        }
        ptr += (size_t)n;
        restantes -= (size_t)n;
    }
    return 1;
}

int enviar_trama(int fd, TipoMensaje tipo, const char *payload, uint32_t payload_len) {
    if (payload_len > MAX_PAYLOAD_BYTES) {
        return -1;
    }

    uint8_t t = (uint8_t)tipo;
    uint32_t len_net = htonl(payload_len);

    if (enviar_todo(fd, &t, sizeof(t)) < 0) {
        return -1;
    }
    if (enviar_todo(fd, &len_net, sizeof(len_net)) < 0) {
        return -1;
    }
    if (payload_len > 0 && payload != NULL) {
        if (enviar_todo(fd, payload, payload_len) < 0) {
            return -1;
        }
    }
    return 0;
}

int recibir_trama(int fd, TipoMensaje *tipo_out, char **payload_out, uint32_t *len_out) {
    uint8_t t = 0;
    uint32_t len_net = 0;

    *payload_out = NULL;
    if (len_out) {
        *len_out = 0;
    }

    int st = recibir_todo(fd, &t, sizeof(t));
    if (st <= 0) {
        return st;
    }

    st = recibir_todo(fd, &len_net, sizeof(len_net));
    if (st <= 0) {
        return -1;
    }

    uint32_t payload_len = ntohl(len_net);
    if (payload_len > MAX_PAYLOAD_BYTES) {
        return -1;
    }

    char *buf = malloc((size_t)payload_len + 1);
    if (!buf) {
        return -1;
    }

    if (payload_len > 0) {
        st = recibir_todo(fd, buf, payload_len);
        if (st <= 0) {
            free(buf);
            return -1;
        }
    }
    buf[payload_len] = '\0';

    *tipo_out = (TipoMensaje)t;
    *payload_out = buf;
    if (len_out) {
        *len_out = payload_len;
    }
    return 1;
}