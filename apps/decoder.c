/****************************************************************************************************************************/
/* Alunos: Claudio Igor Garcês Cariolano, Pedro Vinicius da Silva Gonçalves, Davi Guilherme Alencar e Miguel Silveira Sales */
/* Matriculas: 20261045050060, 20261045050590, 20261045050086, 20261045050256                                               */
/* Avaliacao 04: Trabalho Final                                                                                             */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira                                                                               */
/* Compilador: gcc 13.2.0                                                                                                   */
/****************************************************************************************************************************/

#include "btc.h"
#include <string.h>

int main(int argc, char **argv) {
    if (argc != 3 || !strcmp(argv[1], argv[2])) {
        fprintf(stderr, "Uso: %s entrada.bin reconstruida.pgm (arquivos distintos)\n", argv[0]);
        return 1;
    }
    ImagemPGM *img = descomprimir_ambtc(argv[1]);
    if (!img) {
        fprintf(stderr, "Falha na leitura de %s. Confira o cabecalho e os blocos.\n", argv[1]);
        return 1;
    }
    int ok = salvar_pgm(argv[2], img);
    liberar_pgm(img);
    if (!ok) fprintf(stderr, "Falha ao salvar %s.\n", argv[2]);
    return !ok;
}
