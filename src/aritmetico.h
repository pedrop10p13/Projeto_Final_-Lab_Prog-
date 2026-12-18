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
#include <stdlib.h>

#define METADE 0x80000000u
#define QUARTO 0x40000000u

typedef struct {
    Bitstream *fluxo;
    uint32_t inicio, fim, codigo;
    int leitura, pendentes;
    long tamanho;
    unsigned contagem[64][17][2];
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


static int diferenca(Intervalo *a, int valor, int contexto) {
    unsigned mag = abs(valor);
    int n = 0;
    while (n < 8 && simbolo(a, (mag >> n) != 0, a->contagem[contexto][n])) n++;
    if (!n) return 0;
    int negativo = simbolo(a, valor < 0, a->contagem[contexto][8]);
    int v = 1;
    for (int j = n - 2; j >= 0; j--)
        v = 2*v + simbolo(a, (mag >> j) & 1u, a->contagem[contexto][9+j]);
    if (negativo) return -v;
    return v;
}

static int faixa(int d) {
    if (!d) return 0;
    if (d == 1) return 1;
    if (d < 4) return 2;
    return 3;
}

static long mapa(Bitstream *bs, unsigned char *indices, int lado, int leitura) {
    Intervalo a = {.fim = UINT32_MAX, .fluxo = bs, .leitura = leitura};
    if (leitura) a.codigo = ler_bits(bs, 32);
    for (int y = 0; y < lado; y++) {
        for (int x = 0; x < lado; x++) {
            int i = y * lado + x;
            int esq = 0;
            if (x) esq = indices[i-1];
            int cima = esq;
            if (y) cima = indices[i-lado];
            if (!x) esq = cima;
            int canto = esq, prox = cima;
            if (x && y) canto = indices[i-lado-1];
            if (y && x+1 < lado) prox = indices[i-lado+1];
            int menor = esq, maior = cima;
            if (esq > cima) { menor = cima; maior = esq; }
            int pred = esq + cima - canto;
            if (pred < menor) pred = menor;
            if (pred > maior) pred = maior;
            int ctx = 16*faixa(abs(esq-canto)) + 4*faixa(abs(cima-canto))
                    + faixa(abs(prox-cima));
            int delta = 0;
            if (!leitura) delta = indices[i] - pred;
            int v = pred + diferenca(&a, delta, ctx);
            if (leitura) {
                if (bs->erro || v < 0 || v > 255) return 0;
                indices[i] = (unsigned char)v;
            }
        }
    }
    if (leitura) return 1;
    a.pendentes++;
    emitir(&a, a.inicio >= QUARTO);
    if (bs) escrever_bits(bs, 0, 30);
    return 40 + a.tamanho + 30;
}

#endif
