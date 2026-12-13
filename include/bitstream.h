/****************************************************************************************************************************/
/* Alunos: Claudio Igor Garcês Cariolano, Pedro Vinicius da Silva Gonçalves, Davi Guilherme Alencar e Miguel Silveira Sales */
/* Matriculas: 20261045050060, 20261045050590, 20261045050086, 20261045050256                                               */
/* Avaliacao 04: Trabalho Final                                                                                             */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira                                                                               */
/* Compilador: gcc 13.2.0                                                                                                   */
/****************************************************************************************************************************/

#ifndef BITSTREAM_H
#define BITSTREAM_H
#include <stdio.h>

typedef struct {
    FILE *arquivo;
    unsigned char buffer;
    int bits_no_buffer, erro;
} Bitstream;

Bitstream *abrir_bitstream_escrita(const char *caminho);
Bitstream *abrir_bitstream_leitura(const char *caminho);
void escrever_bits(Bitstream *bs, unsigned valor, int n);
unsigned ler_bits(Bitstream *bs, int n);
int fechar_bitstream_escrita(Bitstream *bs);
void fechar_bitstream_leitura(Bitstream *bs);
#endif
