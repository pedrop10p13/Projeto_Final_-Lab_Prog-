/****************************************************************************************************************************/
/* Alunos: Claudio Igor Garcês Cariolano, Pedro Vinicius da Silva Gonçalves, Davi Guilherme Alencar e Miguel Silveira Sales */
/* Matriculas: 20261045050060, 20261045050590, 20261045050086, 20261045050256                                               */
/* Avaliacao 04: Trabalho Final                                                                                             */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira                                                                               */
/* Compilador: gcc 13.2.0                                                                                                   */
/****************************************************************************************************************************/

#include "btc.h"
#include <stdlib.h>
#include <string.h>

static int parametro(const char *s) {
    char *fim;
    long n = strtol(s, &fim, 10);
    return *fim || n < 1 || n > 1024 ? 0 : (int)n;
}

int main(int argc, char **argv) {
    if (argc < 3 || argc > 5 || !strcmp(argv[1], argv[2])) {
        fprintf(stderr, "Uso: %s entrada.pgm saida.bin [bloco] [bits|auto]\n", argv[0]);
        return 1;
    }
    int bloco = argc > 3 ? parametro(argv[3]) : 4;
    int bits = argc > 4 ? parametro(argv[4]) : 8;
    if (argc == 5 && !strcmp(argv[4], "auto")) bits = ADAPTATIVO;
    ImagemPGM *img = ler_pgm(argv[1]);
    if (!img) {
        fprintf(stderr, "Confira o arquivo P2/P5 quadrado, lado 128/256/512/1024 e maxval 1 a 255.\n");
        return 1;
    }
    int ok = comprimir_ambtc(img, argv[2], bloco, bits);
    liberar_pgm(img);
    if (!ok) fprintf(stderr, "Confira a saida, bloco (potencia de 2 de 4 ate o lado) e bits (1 a 8).\n");
    return !ok;
}
