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
#define MODO_DCT 99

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

static int categoria(int v) {
    if (v == 0) return 0;
    int a = (v > 0) ? v : -v;
    int cat = 0;
    while (a > 0) {
        cat++;
        a >>= 1;
    }
    return cat;
}

static int bits_cat(int n) {
    return n + 1;
}

static void escrever_cat(Bitstream *bs, int n) {
    for (int i = 0; i < n; i++) escrever_bits(bs, 0, 1);
    escrever_bits(bs, 1, 1);
}

static void escrever_val_cat(Bitstream *bs, int v, int cat) {
    if (cat == 0) return;
    unsigned code = (v > 0) ? (unsigned)v : (unsigned)(v + (1 << cat) - 1);
    escrever_bits(bs, code, cat);
}

static int bits_dc(int diff) {
    int cat = categoria(diff);
    return bits_cat(cat) + cat;
}

static void escrever_dc(Bitstream *bs, int diff) {
    int cat = categoria(diff);
    escrever_cat(bs, cat);
    escrever_val_cat(bs, diff, cat);
}

static int bits_run(unsigned run) {
    if (run == 0) return 1;
    if (run == 1) return 2;
    if (run <= 3) return 4;
    return 9;
}

static void escrever_run(Bitstream *bs, unsigned run) {
    if (run == 0) {
        escrever_bits(bs, 0, 1);
    } else if (run == 1) {
        escrever_bits(bs, 2, 2);
    } else if (run <= 3) {
        escrever_bits(bs, 6, 3);
        escrever_bits(bs, run - 2, 1);
    } else {
        escrever_bits(bs, 7, 3);
        escrever_bits(bs, run - 4, 6);
    }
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

static long contar_bits_dct(const double *coefs, int nblocos, int q_int) {
    double q = (double)q_int / 100.0;
    if (q < 1.0) q = 1.0;
    long total = 24 + 16;
    int dc_prev = 0;
    for (int b = 0; b < nblocos; b++) {
        const double *cf = &coefs[b * 64];
        int qdc = (int)floor(cf[0] / q + 0.5);
        total += bits_dc(qdc - dc_prev);
        dc_prev = qdc;

        int run = 0;
        for (int k = 1; k < 64; k++) {
            int qv = (int)floor(cf[ZIGZAG[k]] / q + 0.5);
            if (qv == 0) {
                run++;
            } else {
                int cat = categoria(qv);
                total += 1 + bits_run((unsigned)run) + bits_cat(cat - 1) + cat;
                run = 0;
            }
        }
        if (run > 0) total += 1;
    }
    return total;
}

static void gravar_dct(Bitstream *bs, const double *coefs, int nblocos, int q_int) {
    double q = (double)q_int / 100.0;
    if (q < 1.0) q = 1.0;
    escrever_bits(bs, (unsigned)q_int, 16);
    int dc_prev = 0;
    for (int b = 0; b < nblocos && !bs->erro; b++) {
        const double *cf = &coefs[b * 64];
        int qdc = (int)floor(cf[0] / q + 0.5);
        escrever_dc(bs, qdc - dc_prev);
        dc_prev = qdc;

        int run = 0;
        for (int k = 1; k < 64; k++) {
            int qv = (int)floor(cf[ZIGZAG[k]] / q + 0.5);
            if (qv == 0) {
                run++;
            } else {
                int cat = categoria(qv);
                escrever_bits(bs, 1, 1);
                escrever_run(bs, (unsigned)run);
                escrever_cat(bs, cat - 1);
                escrever_val_cat(bs, qv, cat);
                run = 0;
            }
        }
        if (run > 0) escrever_bits(bs, 0, 1);
    }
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
    int lo = 100, hi = 25000, melhor_q = 25000;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (contar_bits_dct(coefs, nblocos, mid) <= orcamento) {
            melhor_q = mid;
            hi = mid - 1;
        } else {
            lo = mid + 1;
        }
    }

    Bitstream *bs = abrir_bitstream_escrita(saida);
    if (!bs) {
        free(coefs);
        return 0;
    }
    escrever_bits(bs, expoente(lado), 8);
    escrever_bits(bs, 3, 8);
    escrever_bits(bs, MODO_DCT, 8);
    gravar_dct(bs, coefs, nblocos, melhor_q);
    free(coefs);
    return fechar_bitstream_escrita(bs);
}
