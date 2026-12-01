#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define FIFO_PATH "/tmp/fifo_parcial"

#define MAX_ITERATIONS 200

#define EULER 2.71

double factorial(int n);

int main(){
    // printf("%d\n", factorial(0));

    pid_t pid;

    int mkfifo_result = mkfifo(FIFO_PATH, 0666);

    if (mkfifo_result == -1 && errno != EEXIST) {
        perror("Error creating fifo");
        exit(-1);
    }

    pid = fork();

    if (pid == -1) {
        perror("Fork Error");
        exit(-1);
    }
    if(pid == 0){

        double factoriales_pares = 0.0;
        int write_fd = open(FIFO_PATH, O_WRONLY);
        if(write_fd == -1) {
            perror("Error abriendo FIFO para escritura");
            unlink(FIFO_PATH);
            exit(-1);
        }

        for(int i = 0; i < MAX_ITERATIONS; i += 2){
            factoriales_pares += 1.0 / factorial(i);
        }

        write(write_fd, &factoriales_pares, sizeof(factoriales_pares));
    } else {
        double factoriales_impares = 0.0;
        int read_fd = open(FIFO_PATH, O_RDONLY);
        if(read_fd == -1) {
            perror("Error abriendo FIFO para lectura");
            unlink(FIFO_PATH);
            exit(-1);
        }

        for(int i = 1; i < MAX_ITERATIONS; i += 2){
            factoriales_impares += 1.0 / factorial(i);
        }
        

        double valor_hijo;
        read(read_fd, (void *)&valor_hijo, sizeof(valor_hijo));

        double aproximacion_euler = factoriales_impares + valor_hijo;
        
        printf("El valor aproximado de euler con %i iteraciones: %f\n", MAX_ITERATIONS, aproximacion_euler);
    }
}

double factorial(int n){
    if(n == 0){
        return 1.0;
    }

    double acc = 1.0;
    for (int i = 1; i <= n; i += 1) {
        acc = i * acc;
    }

    return acc;
}

