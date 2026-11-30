#ifndef PROTOCOLO_H
#define PROTOCOLO_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    MSG_CONSULTA  = 1,
    MSG_SALIR     = 2,
    MSG_RESPUESTA = 3
} TipoMensaje;

int enviar_todo(int fd, const void *buf, size_t len);
int recibir_todo(int fd, void *buf, size_t len);
int enviar_trama(int fd, TipoMensaje tipo, const char *payload, uint32_t payload_len);
int recibir_trama(int fd, TipoMensaje *tipo_out, char **payload_out, uint32_t *len_out);

#endif