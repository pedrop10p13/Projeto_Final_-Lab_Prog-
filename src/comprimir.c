/*********************************************************/
/* Alunos: Claudio, Pedro, Davi e Miguel (completar)      */
/* Matriculas: preencher                                 */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira             */
/* Compilador: preencher nome e versao                   */
/*********************************************************/

#include "btc.h"

static int expoente(int n) {
    int e = 0;
    while (n > 1) {
        n >>= 1;
        e++;
    }
    return e;
}

static int custo(int soma, int n, int tom) {
    return tom * (n * tom - 2 * soma);
}

static void qualidade(Bitstream *bs, const ImagemPGM *img, int x, int y) {
    int pixels[16], ordem[16], soma = 0;
    for (int i = 0; i < 16; i++) {
        pixels[i] = img->dados[(y + i / 4) * img->largura + x + i % 4];
        soma += pixels[i];
        int j = i;
        while (j > 0 && pixels[ordem[j - 1]] > pixels[i]) {
            ordem[j] = ordem[j - 1];
            j--;
        }
        ordem[j] = i;
    }

    int alto = soma / 32, baixo = alto;
    int melhor = custo(soma, 16, 2 * alto + 1);
    unsigned mapa = 65535u, candidato = mapa;
    int parcial = 0;
    for (int k = 1; k < 16; k++) {
        int pos = ordem[k - 1];
        parcial += pixels[pos];
        candidato &= ~(1u << (15 - pos));
        int b = parcial / (2 * k);
        int a = (soma - parcial) / (2 * (16 - k));
        int erro = custo(parcial, k, 2 * b + 1)
                 + custo(soma - parcial, 16 - k, 2 * a + 1);
        if (erro < melhor) {
            melhor = erro;
            alto = a;
            baixo = b;
            mapa = candidato;
        }
    }
    escrever_bits(bs, alto, 7);
    escrever_bits(bs, baixo, 7);
    escrever_bits(bs, mapa, 16);
}

static void codificar_bloco(Bitstream *bs, const ImagemPGM *img, int x, int y,
                            int bloco, int bits) {
    if (bloco == 4 && bits == 7) {
        qualidade(bs, img, x, y);
        return;
    }
    int total = bloco * bloco;
    long soma = 0, soma_alta = 0;
    int altos = 0;
    for (int j = 0; j < bloco; j++)
        for (int i = 0; i < bloco; i++)
            soma += img->dados[(y + j) * img->largura + x + i];

    double media = (double)soma / total;
    for (int j = 0; j < bloco; j++) {
        for (int i = 0; i < bloco; i++) {
            int pixel = img->dados[(y + j) * img->largura + x + i];
            if (pixel >= media) {
                soma_alta += pixel;
                altos++;
            }
        }
    }
    int baixos = total - altos;
    int alto = (int)((soma_alta + altos / 2) / altos);
    int baixo = baixos ? (int)((soma - soma_alta + baixos / 2) / baixos) : alto;
    escrever_bits(bs, alto >> (8 - bits), bits);
    escrever_bits(bs, baixo >> (8 - bits), bits);
    for (int j = 0; j < bloco; j++)
        for (int i = 0; i < bloco; i++)
            escrever_bits(bs, img->dados[(y + j) * img->largura + x + i] >= media, 1);
}

int comprimir_ambtc(const ImagemPGM *img, const char *saida, int bloco, int bits) {
    if (!img || !img->dados || img->largura != img->altura || bloco < 4
        || bloco > img->largura || (bloco & (bloco - 1)) || bits < 1 || bits > 8)
        return 0;
    int lado = img->largura;
    if (lado != 128 && lado != 256 && lado != 512 && lado != 1024) return 0;
    Bitstream *bs = abrir_bitstream_escrita(saida);
    if (!bs) return 0;
    escrever_bits(bs, expoente(lado), 8);
    escrever_bits(bs, expoente(bloco), 8);
    escrever_bits(bs, bits, 8);
    for (int y = 0; y < lado && !bs->erro; y += bloco)
        for (int x = 0; x < lado && !bs->erro; x += bloco)
            codificar_bloco(bs, img, x, y, bloco, bits);
    return fechar_bitstream_escrita(bs);
}
