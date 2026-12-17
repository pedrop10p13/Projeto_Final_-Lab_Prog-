/****************************************************************************************************************************/
/* Alunos: Claudio Igor Garcês Cariolano, Pedro Vinicius da Silva Gonçalves, Davi Guilherme Alencar e Miguel Silveira Sales */
/* Matriculas: 20261045050060, 20261045050590, 20261045050086, 20261045050256                                               */
/* Avaliacao 04: Trabalho Final                                                                                             */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira                                                                               */
/* Compilador: gcc 13.2.0                                                                                                   */
/****************************************************************************************************************************/

#ifndef ARITMETICO_H
#define ARITMETICO_H
#include "bitstream.h"
#include <stdint.h>

#define METADE 0x80000000u
#define QUARTO 0x40000000u

typedef struct {
    Bitstream *fluxo;
    uint32_t inicio, fim, codigo;
    int leitura, pendentes;
    long tamanho;
    unsigned contagem[64][4][13][2];
} Intervalo;

static void emitir(Intervalo *a, unsigned bit) {
    a->tamanho += 1 + a->pendentes;
    if (a->fluxo) {
        escrever_bits(a->fluxo, bit, 1);
        for (int i = 0; i < a->pendentes; i++)
            escrever_bits(a->fluxo, 1 - bit, 1);
    }
    a->pendentes = 0;
}

static unsigned simbolo(Intervalo *a, unsigned bit, unsigned *freq) {
    uint64_t largura = (uint64_t)a->fim - a->inicio + 1;
    uint32_t corte = a->inicio + largura / 2;
    if (freq) {
        corte = a->inicio + largura * (freq[0]+1) / (freq[0]+freq[1]+2);
    }
    if (a->leitura) bit = a->codigo >= corte;
    if (bit) a->inicio = corte;
    else a->fim = corte - 1;
    if (freq) freq[bit]++;
    for (;;) {
        if ((a->inicio ^ a->fim) < METADE) {
            if (!a->leitura) emitir(a, a->inicio >> 31);
        } else if (a->inicio >= QUARTO && a->fim < 3u * QUARTO) {
            a->pendentes++;
            a->inicio -= QUARTO;
            a->fim -= QUARTO;
            if (a->leitura) a->codigo -= QUARTO;
        } else break;
        a->inicio <<= 1;
        a->fim = (a->fim << 1) | 1u;
        if (a->leitura) a->codigo = (a->codigo << 1) | ler_bits(a->fluxo, 1);
    }
    return bit;
}

static int coeficiente(Intervalo *a, int valor, int k, int contexto) {
    unsigned magnitude = valor < 0 ? -valor : valor;
    int n = 0;
    while (n < 12 && simbolo(a, magnitude >> n != 0, a->contagem[k][contexto][n])) n++;
    if (!n) return 0;
    unsigned negativo = simbolo(a, valor < 0, NULL);
    unsigned resultado = 1;
    for (int i = n - 2; i >= 0; i--)
        resultado = 2 * resultado + simbolo(a, (magnitude >> i) & 1u, NULL);
    if (negativo) return -(int)resultado;
    return (int)resultado;
}

static int contexto_ac(int ativos, int k) {
    if (ativos == 0) return 0;
    if (ativos * 4 < k) return 1;
    if (ativos * 2 < k) return 2;
    return 3;
}

#endif
