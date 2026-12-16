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

static const int QBASE[64] = {
     8,  6,  5,  8, 12, 20, 26, 31,
     6,  6,  7, 10, 13, 29, 30, 28,
     7,  7,  8, 12, 20, 29, 35, 28,
     7,  9, 11, 15, 26, 44, 40, 31,
     9, 11, 19, 28, 34, 55, 52, 39,
    12, 18, 28, 32, 41, 52, 57, 46,
    25, 32, 39, 44, 52, 61, 60, 51,
    36, 46, 48, 49, 56, 50, 52, 50
};

static int expoente(int n) {
    int e = 0;
    while (n > 1) {
        n >>= 1;
        e++;
    }
    return e;
}

static int bits_unsigned_eg(unsigned v) {
    unsigned code = v + 1u;
    int len = 0;
    while (code > 0) {
        len++;
        code >>= 1;
    }
    return 2 * len - 1;
}

static void escrever_unsigned_eg(Bitstream *bs, unsigned v) {
    unsigned code = v + 1u;
    int len = 0;
    unsigned tmp = code;
    while (tmp > 0) {
        len++;
        tmp >>= 1;
    }
    for (int i = 0; i < len - 1; i++) escrever_bits(bs, 0, 1);
    escrever_bits(bs, code, len);
}

static unsigned mapear_signed(int v) {
    return (v > 0) ? (unsigned)(2 * v - 1) : (unsigned)(-2 * v);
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
    double scale = (double)q_int / 100.0;
    double qmat[64];
    for (int i = 0; i < 64; i++) {
        double v = QBASE[i] * scale;
        qmat[i] = (v < 1.0) ? 1.0 : v;
    }
    long total = 24 + 16;
    int dc_prev = 0;
    for (int b = 0; b < nblocos; b++) {
        const double *cf = &coefs[b * 64];
        int qdc = (int)floor(cf[0] / qmat[0] + 0.5);
        total += bits_unsigned_eg(mapear_signed(qdc - dc_prev));
        dc_prev = qdc;

        int run = 0;
        for (int k = 1; k < 64; k++) {
            int idx = ZIGZAG[k];
            int qv = (int)floor(cf[idx] / qmat[idx] + 0.5);
            if (qv == 0) {
                run++;
            } else {
                total += bits_unsigned_eg((unsigned)run);
                total += bits_unsigned_eg(mapear_signed(qv));
                run = 0;
            }
        }
        if (run > 0) total += bits_unsigned_eg(64u);
    }
    return total;
}

static void gravar_dct(Bitstream *bs, const double *coefs, int nblocos, int q_int) {
    double scale = (double)q_int / 100.0;
    double qmat[64];
    for (int i = 0; i < 64; i++) {
        double v = QBASE[i] * scale;
        qmat[i] = (v < 1.0) ? 1.0 : v;
    }
    escrever_bits(bs, (unsigned)q_int, 16);
    int dc_prev = 0;
    for (int b = 0; b < nblocos && !bs->erro; b++) {
        const double *cf = &coefs[b * 64];
        int qdc = (int)floor(cf[0] / qmat[0] + 0.5);
        escrever_unsigned_eg(bs, mapear_signed(qdc - dc_prev));
        dc_prev = qdc;

        int run = 0;
        for (int k = 1; k < 64; k++) {
            int idx = ZIGZAG[k];
            int qv = (int)floor(cf[idx] / qmat[idx] + 0.5);
            if (qv == 0) {
                run++;
            } else {
                escrever_unsigned_eg(bs, (unsigned)run);
                escrever_unsigned_eg(bs, mapear_signed(qv));
                run = 0;
            }
        }
        if (run > 0) escrever_unsigned_eg(bs, 64u);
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
    int lo = 1, hi = 4000, melhor_q = 4000;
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
