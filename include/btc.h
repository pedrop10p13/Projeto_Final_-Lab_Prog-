/****************************************************************************************************************************/
/* Alunos: Claudio Igor Garcês Cariolano, Pedro Vinicius da Silva Gonçalves, Davi Guilherme Alencar e Miguel Silveira Sales */
/* Matriculas: 20261045050060, 20261045050590, 20261045050086, 20261045050256                                               */
/* Avaliacao 04: Trabalho Final                                                                                             */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira                                                                               */
/* Compilador: gcc 13.2.0                                                                                                   */
/****************************************************************************************************************************/

#ifndef BTC_H
#define BTC_H
#define ADAPTATIVO 128
#define DCT_PREFIXO 99
#define DCT_ARITMETICA 100
#include "pgm.h"
#include "bitstream.h"

typedef struct {
    int lado, bloco, bits;
} Parametros;

int ler_cabecalho(Bitstream *bs, Parametros *p);
int comprimir_ambtc(const ImagemPGM *img, const char *saida, int bloco, int bits);
ImagemPGM *descomprimir_ambtc(const char *entrada);
#endif
