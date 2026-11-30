CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11 -Iinclude
LDFLAGS_SERVER = -pthread

BIN_DIR = bin

SERVER_SRC = consultas/src/server.c limpieza/src/protocolo.c flujoTCP/src/csv_busqueda.c
CLIENT_SRC = operacion/src/client.c limpieza/src/protocolo.c

SERVER_BIN = $(BIN_DIR)/server
CLIENT_BIN = $(BIN_DIR)/client

.PHONY: all clean

all: $(SERVER_BIN) $(CLIENT_BIN)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(SERVER_BIN): $(BIN_DIR) $(SERVER_SRC) include/protocolo.h
	$(CC) $(CFLAGS) $(SERVER_SRC) -o $@ $(LDFLAGS_SERVER)

$(CLIENT_BIN): $(BIN_DIR) $(CLIENT_SRC) include/protocolo.h
	$(CC) $(CFLAGS) $(CLIENT_SRC) -o $@

clean:
	rm -rf $(BIN_DIR)