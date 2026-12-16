/****************************************************************************************************************************/
/* Alunos: Claudio Igor Garcês Cariolano, Pedro Vinicius da Silva Gonçalves, Davi Guilherme Alencar e Miguel Silveira Sales */
/* Matriculas: 20261045050060, 20261045050590, 20261045050086, 20261045050256                                               */
/* Avaliacao 04: Trabalho Final                                                                                             */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira                                                                               */
/* Compilador: gcc 13.2.0                                                                                                   */
/****************************************************************************************************************************/

#include "btc.h"
#include <math.h>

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

int ler_cabecalho(Bitstream *bs, Parametros *p) {
    unsigned lado = ler_bits(bs, 8);
    unsigned bloco = ler_bits(bs, 8);
    unsigned bits = ler_bits(bs, 8);
    if (bs->erro || lado < 7 || lado > 10 || bloco < 2 || bloco > lado) return 0;
    if (bits != MODO_DCT && (bits < 1 || (bits > 8 && !(bits == ADAPTATIVO && bloco == 2)))) return 0;
    p->lado = 1 << lado;
    p->bloco = 1 << bloco;
    p->bits = (int)bits;
    return 1;
}

static int ler_signed_eg(Bitstream *bs) {
    int zeros = 0;
    while (!bs->erro) {
        unsigned b = ler_bits(bs, 1);
        if (b == 1) break;
        zeros++;
        if (zeros > 24) return 0;
    }
    unsigned resto = (zeros > 0) ? ler_bits(bs, zeros) : 0;
    unsigned code = ((1u << zeros) - 1u) + resto;
    if (code == 0) return 0;
    return (code & 1u) ? (int)((code + 1u) >> 1) : -(int)(code >> 1);
}

static unsigned ler_unsigned_eg(Bitstream *bs) {
    int zeros = 0;
    while (!bs->erro) {
        unsigned b = ler_bits(bs, 1);
        if (b == 1) break;
        zeros++;
        if (zeros > 24) return 0;
    }
    unsigned resto = (zeros > 0) ? ler_bits(bs, zeros) : 0;
    return ((1u << zeros) - 1u) + resto;
}

static void idct_8x8(const double coef[64], double out[64]) {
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
        for (int x = 0; x < 8; x++) {
            double s = 0.0;
            for (int u = 0; u < 8; u++) s += coef[y * 8 + u] * c[u][x];
            tmp[y * 8 + x] = s;
        }
    }
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            double s = 0.0;
            for (int v = 0; v < 8; v++) s += tmp[v * 8 + x] * c[v][y];
            out[y * 8 + x] = s;
        }
    }
}

static int descomprimir_dct(Bitstream *bs, ImagemPGM *img) {
    int lado = img->largura;
    unsigned q_int = ler_bits(bs, 16);
    if (bs->erro || q_int == 0) return 0;
    double scale = (double)q_int / 100.0;
    double qmat[64];
    for (int i = 0; i < 64; i++) {
        double v = QBASE[i] * scale;
        qmat[i] = (v < 1.0) ? 1.0 : v;
    }
    int dc_prev = 0;
    for (int by = 0; by < lado; by += 8) {
        for (int bx = 0; bx < lado; bx += 8) {
            int qcoef[64];
            for (int i = 0; i < 64; i++) qcoef[i] = 0;
            int dc_diff = ler_signed_eg(bs);
            if (bs->erro) return 0;
            dc_prev += dc_diff;
            qcoef[0] = dc_prev;

            int k = 1;
            while (k < 64) {
                unsigned run = ler_unsigned_eg(bs);
                if (bs->erro) return 0;
                if (run == 64) break;
                k += (int)run;
                if (k >= 64) return 0;
                int val = ler_signed_eg(bs);
                if (bs->erro) return 0;
                qcoef[ZIGZAG[k]] = val;
                k++;
            }

            double coef[64], pix[64];
            for (int i = 0; i < 64; i++) coef[i] = qcoef[i] * qmat[i];
            idct_8x8(coef, pix);
            for (int y = 0; y < 8; y++) {
                for (int x = 0; x < 8; x++) {
                    int val = (int)floor(pix[y * 8 + x] + 128.5);
                    if (val < 0) val = 0;
                    if (val > 255) val = 255;
                    img->dados[(by + y) * lado + (bx + x)] = (unsigned char)val;
                }
            }
        }
    }
    return 1;
}

ImagemPGM *descomprimir_ambtc(const char *entrada) {
    Bitstream *bs = abrir_bitstream_leitura(entrada);
    if (!bs) return NULL;
    Parametros p;
    ImagemPGM *img = NULL;
    if (!ler_cabecalho(bs, &p)) goto fim;
    img = criar_pgm(p.lado, 255);
    if (!img) goto fim;
    if (p.bits == MODO_DCT) {
        if (!descomprimir_dct(bs, img)) goto invalido;
    } else {
        goto invalido;
    }
    if (bs->bits_no_buffer && ler_bits(bs, bs->bits_no_buffer) != 0) goto invalido;
    if (fgetc(bs->arquivo) != EOF || ferror(bs->arquivo)) goto invalido;
    goto fim;
invalido:
    liberar_pgm(img);
    img = NULL;
fim:
    fechar_bitstream_leitura(bs);
    return img;
}
