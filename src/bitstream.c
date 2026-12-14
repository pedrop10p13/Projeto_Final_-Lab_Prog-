/****************************************************************************************************************************/
/* Alunos: Claudio Igor Garcês Cariolano, Pedro Vinicius da Silva Gonçalves, Davi Guilherme Alencar e Miguel Silveira Sales */
/* Matriculas: 20261045050060, 20261045050590, 20261045050086, 20261045050256                                               */
/* Avaliacao 04: Trabalho Final                                                                                             */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira                                                                               */
/* Compilador: gcc 13.2.0                                                                                                   */
/****************************************************************************************************************************/

#include "bitstream.h"
#include <stdlib.h>
#include <limits.h>

static Bitstream *abrir(const char *caminho, const char *modo) {
    Bitstream *bs = calloc(1, sizeof *bs);
    if (!bs) return NULL;
    bs->arquivo = fopen(caminho, modo);
    if (!bs->arquivo) {
        free(bs);
        return NULL;
    }
    return bs;
}

Bitstream *abrir_bitstream_escrita(const char *caminho) {
    return abrir(caminho, "wb");
}

Bitstream *abrir_bitstream_leitura(const char *caminho) {
    return abrir(caminho, "rb");
}

void escrever_bits(Bitstream *bs, unsigned valor, int n) {
    if (n < 1 || n > (int)(sizeof valor * CHAR_BIT)) bs->erro = 1;
    if (bs->erro) return;
    for (int i = n - 1; i >= 0; i--) {
        bs->buffer = (unsigned char)((bs->buffer << 1) | ((valor >> i) & 1u));
        bs->bits_no_buffer++;
        if (bs->bits_no_buffer == 8) {
            if (fputc(bs->buffer, bs->arquivo) == EOF) bs->erro = 1;
            bs->bits_no_buffer = 0;
            bs->buffer = 0;
        }
    }
}

unsigned ler_bits(Bitstream *bs, int n) {
    unsigned valor = 0;
    if (n < 1 || n > (int)(sizeof valor * CHAR_BIT)) bs->erro = 1;
    if (bs->erro) return 0;
    for (int i = 0; i < n; i++) {
        if (!bs->bits_no_buffer) {
            int c = fgetc(bs->arquivo);
            if (c == EOF) {
                bs->erro = 1;
                return 0;
            }
            bs->buffer = (unsigned char)c;
            bs->bits_no_buffer = 8;
        }
        bs->bits_no_buffer--;
        unsigned bit = (bs->buffer >> bs->bits_no_buffer) & 1u;
        valor = (valor << 1) | bit;
    }
    return valor;
}

int fechar_bitstream_escrita(Bitstream *bs) {
    if (!bs) return 0;
    if (bs->bits_no_buffer) escrever_bits(bs, 0, 8 - bs->bits_no_buffer);
    int ok = fclose(bs->arquivo) == 0 && !bs->erro;
    free(bs);
    return ok;
}

void fechar_bitstream_leitura(Bitstream *bs) {
    if (bs) fclose(bs->arquivo);
    free(bs);
}
