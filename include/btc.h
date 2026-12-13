/*********************************************************/
/* Alunos: Claudio, Pedro, Davi e Miguel (completar)      */
/* Matriculas: preencher                                 */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira             */
/* Compilador: preencher nome e versao                   */
/*********************************************************/

#ifndef BTC_H
#define BTC_H
#define ADAPTATIVO 128
#include "pgm.h"
#include "bitstream.h"

typedef struct {
    int lado, bloco, bits;
} Parametros;

int ler_cabecalho(Bitstream *bs, Parametros *p);
int comprimir_ambtc(const ImagemPGM *img, const char *saida, int bloco, int bits);
ImagemPGM *descomprimir_ambtc(const char *entrada);
#endif
