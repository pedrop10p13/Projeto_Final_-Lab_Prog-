/****************************************************************************************************************************/
/* Alunos: Claudio Igor Garcês Cariolano, Pedro Vinicius da Silva Gonçalves, Davi Guilherme Alencar e Miguel Silveira Sales */
/* Matriculas: 20261045050060, 20261045050590, 20261045050086, 20261045050256                                               */
/* Avaliacao 04: Trabalho Final                                                                                             */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira                                                                               */
/* Compilador: gcc 13.2.0                                                                                                   */
/****************************************************************************************************************************/

#include "btc.h"
#include "aritmetico.h"

int ler_cabecalho(Bitstream *bs, Parametros *p) {
    unsigned lado = ler_bits(bs, 8);
    unsigned bloco = ler_bits(bs, 8);
    unsigned bits = ler_bits(bs, 8);
    if (bs->erro || lado < 7 || lado > 10 || bloco < 2 || bloco > lado
        || bits < 1 || (bits > 8 && !((bits == ADAPTATIVO || bits == ANTERIOR) && bloco == 2))) return 0;
    p->lado = 1 << lado;
    p->bloco = 1 << bloco;
    p->bits = (int)bits;
    return 1;
}

static unsigned char ler_tom(Bitstream *bs, int bits) {
    unsigned codigo = ler_bits(bs, bits);
    unsigned passo = 1u << (8 - bits);
    return (unsigned char)(codigo * passo + passo / 2);
}

static int reconstruir_bloco(Bitstream *bs, ImagemPGM *img, Parametros p, int x, int y) {
    if (p.bits == ANTERIOR) {
        if (!ler_bits(bs, 1)) p.bits = 7;
        else if (!ler_bits(bs, 1)) {
            unsigned char t = (unsigned char)ler_bits(bs, 8);
            for (int i = 0; i < 16; i++)
                img->dados[(y + i / 4) * p.lado + x + i % 4] = t;
            return !bs->erro;
        } else if (!ler_bits(bs, 1)) p.bits = 8;
        else {
            unsigned char tons[3];
            for (int i = 0; i < 3; i++) tons[i] = (unsigned char)ler_bits(bs, 8);
            unsigned mapa = ler_bits(bs, 26);
            if (bs->erro || tons[0] > tons[1] || tons[1] > tons[2] || mapa >= 43046721u) return 0;
            for (int i = 15; i >= 0; i--) {
                img->dados[(y + i / 4) * p.lado + x + i % 4] = tons[mapa % 3];
                mapa /= 3;
            }
            return 1;
        }
    }
    unsigned char alto = ler_tom(bs, p.bits);
    unsigned char baixo = ler_tom(bs, p.bits);
    if (bs->erro || alto < baixo) return 0;
    if (p.bloco == 4) {
        unsigned mapa = ler_bits(bs, 16);
        if (bs->erro) return 0;
        for (int i = 0; i < 16; i++) {
            int indice = (y + i / 4) * p.lado + x + i % 4;
            unsigned mascara = 1u << (15 - i);
            if (mapa & mascara) {
                img->dados[indice] = alto;
            } else {
                img->dados[indice] = baixo;
            }
        }
        return 1;
    }
    for (int dy = 0; dy < p.bloco; dy++) {
        int inicio = (y + dy) * p.lado + x;
        for (int dx = 0; dx < p.bloco; dx++) {
            unsigned bit = ler_bits(bs, 1);
            if (bs->erro) return 0;
            if (bit == 1) {
                img->dados[inicio + dx] = alto;
            } else {
                img->dados[inicio + dx] = baixo;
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
    if (p.bits == ADAPTATIVO) {
        int q = ler_bits(bs,16);
        if (q < 100 || q > 25500 || !mapa(bs,img->dados,p.lado,1)) goto invalido;
        for (int i = 0; i < p.lado*p.lado; i++) {
            int v = (img->dados[i]*q+50)/100;
            if (v > 255) v = 255;
            img->dados[i] = (unsigned char)v;
        }
    } else for (int y = 0; y < p.lado; y += p.bloco)
        for (int x = 0; x < p.lado; x += p.bloco)
            if (!reconstruir_bloco(bs, img, p, x, y)) goto invalido;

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
