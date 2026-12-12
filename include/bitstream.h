/*********************************************************/
/* Alunos: Claudio, Pedro, Davi e Miguel (completar)      */
/* Matriculas: preencher                                 */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira             */
/* Compilador: preencher nome e versao                   */
/*********************************************************/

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
