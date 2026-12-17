/****************************************************************************************************************************/
/* Alunos: Claudio Igor Garcês Cariolano, Pedro Vinicius da Silva Gonçalves, Davi Guilherme Alencar e Miguel Silveira Sales */
/* Matriculas: 20261045050060, 20261045050590, 20261045050086, 20261045050256                                               */
/* Avaliacao 04: Trabalho Final                                                                                             */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira                                                                               */
/* Compilador: gcc 13.2.0                                                                                                   */
/****************************************************************************************************************************/

#include "btc.h"
#include <math.h>
#include <stdlib.h>

#define PI 3.14159265358979323846


static const int ZIGZAG[64] = {
     0,  1,  8, 16,  9,  2,  3, 10,
    17, 24, 32, 25, 18, 11,  4,  5,
    12, 19, 26, 33, 40, 48, 41, 34,
    27, 20, 13,  6,  7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36,
    29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46,
    53, 60, 61, 54, 47, 55, 62, 63
};

static int expoente(int n) {
    int e = 0;
    while (n > 1) {
        n >>= 1;
        e++;
    }
    return e;
}

static void dct_8x8(const double pix[64], double out[64]) {
    static double c[8][8];
    static int init = 0;
    if (!init) {
        for (int u = 0; u < 8; u++) {
            double alpha = (u == 0) ? sqrt(1.0 / 8.0) : sqrt(2.0 / 8.0);
            for (int x = 0; x < 8; x++)
                c[u][x] = alpha * cos((2.0 * x + 1.0) * u * PI / 16.0);
        }
        init = 1;
    }
    double tmp[64];
    for (int y = 0; y < 8; y++) {
        for (int u = 0; u < 8; u++) {
            double s = 0.0;
            for (int x = 0; x < 8; x++) s += pix[y * 8 + x] * c[u][x];
            tmp[y * 8 + u] = s;
        }
    }
    for (int u = 0; u < 8; u++) {
        for (int v = 0; v < 8; v++) {
            double s = 0.0;
            for (int y = 0; y < 8; y++) s += tmp[y * 8 + u] * c[v][y];
            out[v * 8 + u] = s;
        }
    }
}

#include "aritmetico.h"

static long codificar(Bitstream *bs, const double *coefs, int nblocos, int q_int) {
    Intervalo a = {.fim = UINT32_MAX, .fluxo = bs};
    double q = q_int / 100.0;
    int anterior = 0;
    for (int b = 0; b < nblocos; b++) {
        const double *cf = coefs + b * 64;
        int dc = (int)round(cf[0] / q);
        coeficiente(&a, dc - anterior, 0, 0);
        anterior = dc;
        int ativos = 0;
        for (int k = 1; k < 64; k++) {
            double v = cf[ZIGZAG[k]] / q;
            int valor = (int)round(v);
            if (fabs(v) < 0.72) valor = 0;
            coeficiente(&a, valor, k, contexto_ac(ativos, k));
            if (valor) ativos++;
        }
    }
    a.pendentes++;
    emitir(&a, a.inicio >= QUARTO);
    if (bs) escrever_bits(bs, 0, 30);
    return 40 + a.tamanho + 30;
}

int comprimir_ambtc(const ImagemPGM *img, const char *saida, int bloco, int bits) {
    if (!img || !img->dados || img->largura != img->altura) return 0;
    int lado = img->largura;
    if (lado != 128 && lado != 256 && lado != 512 && lado != 1024) return 0;
    (void)bloco;
    (void)bits;
    
    int nb_lado = lado / 8;
    int nblocos = nb_lado * nb_lado;
    double *coefs = malloc((size_t)nblocos * 64 * sizeof(double));
    if (!coefs) return 0;

    int b = 0;
    for (int by = 0; by < lado; by += 8) {
        for (int bx = 0; bx < lado; bx += 8) {
            double pix[64];
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++)
                    pix[y * 8 + x] = (double)img->dados[(by + y) * lado + (bx + x)] - 128.0;
            dct_8x8(pix, &coefs[b * 64]);
            b++;
        }
    }

    long orcamento = 2L * lado * lado;
    int lo = 100, hi = 25000, melhor_q = 0;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (codificar(NULL, coefs, nblocos, mid) <= orcamento) {
            melhor_q = mid;
            hi = mid - 1;
        } else {
            lo = mid + 1;
        }
    }

    if (!melhor_q) {
        melhor_q = 65535;
        if (codificar(NULL, coefs, nblocos, melhor_q) > orcamento) {
            free(coefs);
            return 0;
        }
    }
    Bitstream *bs = abrir_bitstream_escrita(saida);
    if (!bs) {
        free(coefs);
        return 0;
    }
    escrever_bits(bs, expoente(lado), 8);
    escrever_bits(bs, 3, 8);
    escrever_bits(bs, DCT_ARITMETICA, 8);
    escrever_bits(bs, melhor_q, 16);
    codificar(bs, coefs, nblocos, melhor_q);
    free(coefs);
    return fechar_bitstream_escrita(bs);
}
