/****************************************************************************************************************************/
/* Alunos: Claudio Igor Garcês Cariolano, Pedro Vinicius da Silva Gonçalves, Davi Guilherme Alencar e Miguel Silveira Sales */
/* Matriculas: 20261045050060, 20261045050590, 20261045050086, 20261045050256                                               */
/* Avaliacao 04: Trabalho Final                                                                                             */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira                                                                               */
/* Compilador: gcc 13.2.0                                                                                                   */
/****************************************************************************************************************************/

#include "btc.h"
#include <math.h>
#include "aritmetico.h"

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

int ler_cabecalho(Bitstream *bs, Parametros *p) {
    unsigned lado = ler_bits(bs, 8);
    unsigned bloco = ler_bits(bs, 8);
    unsigned bits = ler_bits(bs, 8);
    if (bs->erro || lado < 7 || lado > 10 || bloco != 3) return 0;
    if (bits != DCT_PREFIXO && bits != DCT_ARITMETICA) return 0;
    p->lado = 1 << lado;
    p->bloco = 1 << bloco;
    p->bits = (int)bits;
    return 1;
}

static int ler_cat(Bitstream *bs) {
    int n = 0;
    while (!bs->erro) {
        if (ler_bits(bs, 1) == 1) break;
        n++;
        if (n > 15) return 0;
    }
    return n;
}

static int ler_val_cat(Bitstream *bs, int cat) {
    if (cat == 0) return 0;
    unsigned v = ler_bits(bs, cat);
    unsigned lim = 1u << (cat - 1);
    if (v >= lim) return (int)v;
    return (int)v - (int)((1u << cat) - 1u);
}

static int ler_signed_dc(Bitstream *bs) {
    int cat = ler_cat(bs);
    return ler_val_cat(bs, cat);
}

static unsigned ler_run(Bitstream *bs) {
    if (ler_bits(bs, 1) == 0) return 0;
    if (ler_bits(bs, 1) == 0) return 1;
    if (ler_bits(bs, 1) == 0) return 2 + ler_bits(bs, 1);
    return 4 + ler_bits(bs, 6);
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

static int descomprimir_dct(Bitstream *bs, ImagemPGM *img, int novo) {
    int lado = img->largura;
    unsigned q_int = ler_bits(bs, 16);
    if (bs->erro || q_int == 0) return 0;
    double q = (double)q_int / 100.0;
    if (q < 1.0) q = 1.0;

    Intervalo a = {.fim = UINT32_MAX, .fluxo = bs, .leitura = 1};
    if (novo) a.codigo = ler_bits(bs, 32);
    int dc_prev = 0;
    for (int by = 0; by < lado; by += 8) {
        for (int bx = 0; bx < lado; bx += 8) {
            int qcoef[64];
            for (int i = 0; i < 64; i++) qcoef[i] = 0;
            if (novo) {
                dc_prev += coeficiente(&a, 0, 0, 0);
                qcoef[0] = dc_prev;
                int ativos = 0;
                for (int k = 1; k < 64; k++) {
                    int v = coeficiente(&a, 0, k, contexto_ac(ativos, k));
                    qcoef[ZIGZAG[k]] = v;
                    if (v) ativos++;
                }
                if (bs->erro || dc_prev < -1024 || dc_prev > 1024) return 0;
            } else {
                int dc_diff = ler_signed_dc(bs);
                if (bs->erro) return 0;
                dc_prev += dc_diff;
                qcoef[0] = dc_prev;

                int k = 1;
                while (k < 64) {
                    if (ler_bits(bs, 1) == 0) break;
                    unsigned run = ler_run(bs);
                    if (bs->erro) return 0;
                    k += (int)run;
                    if (k >= 64) return 0;
                    int cat = ler_cat(bs) + 1;
                    int val = ler_val_cat(bs, cat);
                    if (bs->erro) return 0;
                    qcoef[ZIGZAG[k]] = val;
                    k++;
                }

            }
            double coef[64], pix[64];
            for (int i = 0; i < 64; i++) coef[i] = qcoef[i] * q;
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
    if (!descomprimir_dct(bs, img, p.bits == DCT_ARITMETICA)) goto invalido;
    if (bs->erro) goto invalido;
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
