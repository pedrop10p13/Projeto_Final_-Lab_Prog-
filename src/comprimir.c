/****************************************************************************************************************************/
/* Alunos: Claudio Igor Garcês Cariolano, Pedro Vinicius da Silva Gonçalves, Davi Guilherme Alencar e Miguel Silveira Sales */
/* Matriculas: 20261045050060, 20261045050590, 20261045050086, 20261045050256                                               */
/* Avaliacao 04: Trabalho Final                                                                                             */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira                                                                               */
/* Compilador: gcc 13.2.0                                                                                                   */
/****************************************************************************************************************************/

#include "btc.h"
#include <stdlib.h>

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

typedef struct {
    int a, b, erro;
    unsigned mapa;
} Dupla;

typedef struct {
    int soma[17], ordem[16];
    unsigned mapa[17];
} Amostras;

static Amostras ordenar(const ImagemPGM *img, int x, int y) {
    Amostras s = {0};
    int pixels[16];
    for (int i = 0; i < 16; i++) {
        pixels[i] = img->dados[(y + i / 4) * img->largura + x + i % 4];
        int j = i;
        while (j && pixels[s.ordem[j - 1]] > pixels[i]) {
            s.ordem[j] = s.ordem[j - 1];
            j--;
        }
        s.ordem[j] = i;
    }
    s.mapa[0] = 65535u;
    for (int i = 0; i < 16; i++) {
        s.soma[i+1] = s.soma[i] + pixels[s.ordem[i]];
        s.mapa[i+1] = s.mapa[i] & ~(1u << (15 - s.ordem[i]));
    }
    return s;
}

static int tom(int soma, int n, int bits) {
    if (bits == 7) {
        int codigo = soma / (2 * n);
        return 2 * codigo + 1;
    }
    return (soma + n / 2) / n;
}

static Dupla dupla(const Amostras *s, int bits) {
    int total = s->soma[16];
    int t = tom(total, 16, bits);
    Dupla d = {t, t, custo(total, 16, t), 65535u};
    for (int k = 1; k < 16; k++) {
        int soma = s->soma[k];
        int b = tom(soma, k, bits);
        int a = tom(total - soma, 16 - k, bits);
        int erro = custo(soma, k, b) + custo(total - soma, 16 - k, a);
        if (erro < d.erro) d = (Dupla){a, b, erro, s->mapa[k]};
    }
    return d;
}

static void escrever_dupla(Bitstream *bs, Dupla d, int bits) {
    escrever_bits(bs, d.a >> (8 - bits), bits);
    escrever_bits(bs, d.b >> (8 - bits), bits);
    escrever_bits(bs, d.mapa, 16);
}

#include "aritmetico.h"

static void dividir(const Amostras *s, int ini, int fim, int nivel, unsigned char *tons) {
    int soma = s->soma[fim] - s->soma[ini];
    int n = fim - ini;
    int corte = ini;
    while (corte < fim && (s->soma[corte+1] - s->soma[corte])*n < soma) corte++;
    if (nivel && corte > ini && corte < fim) {
        dividir(s, ini, corte, nivel-1, tons);
        dividir(s, corte, fim, nivel-1, tons);
        return;
    }
    int t = (soma + n/2) / n;
    for (int i = ini; i < fim; i++) tons[s->ordem[i]] = (unsigned char)t;
}

static int adaptativo(Bitstream *bs, const ImagemPGM *img) {
    int lado = img->largura, total = lado * lado;
    unsigned char *tons = malloc(total), *indices = malloc(total);
    if (!tons || !indices) {
        free(tons);
        free(indices);
        return 0;
    }
    for (int y = 0; y < lado; y += 4)
        for (int x = 0; x < lado; x += 4) {
            Amostras s = ordenar(img,x,y);
            unsigned char bloco[16];
            dividir(&s,0,16,4,bloco);
            for (int i = 0; i < 16; i++)
                tons[(y+i/4)*lado+x+i%4] = bloco[i];
        }
    int lo = 100, hi = 25500, escolhido = 0;
    while (lo <= hi) {
        int q = (lo + hi)/2;
        for (int i = 0; i < total; i++) indices[i] = (100*tons[i]+q/2)/q;
        if (mapa(NULL, indices, lado, 0) <= 2L*total) {
            escolhido = q;
            hi = q - 1;
        } else lo = q + 1;
    }
    if (escolhido) {
        escrever_bits(bs, escolhido, 16);
        for (int i = 0; i < total; i++) indices[i] = (100*tons[i]+escolhido/2)/escolhido;
        mapa(bs, indices, lado, 0);
    }
    free(tons);
    free(indices);
    return escolhido && !bs->erro;
}

static void codificar_bloco(Bitstream *bs, const ImagemPGM *img, int x, int y,
                            int bloco, int bits) {
    if (bloco == 4 && bits == 7) {
        Amostras s = ordenar(img, x, y);
        escrever_dupla(bs, dupla(&s, 7), 7);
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
    int baixo = alto;
    if (baixos > 0) {
        long soma_baixa = soma - soma_alta;
        baixo = (int)((soma_baixa + baixos / 2) / baixos);
    }
    escrever_bits(bs, alto >> (8 - bits), bits);
    escrever_bits(bs, baixo >> (8 - bits), bits);
    for (int j = 0; j < bloco; j++)
        for (int i = 0; i < bloco; i++)
            escrever_bits(bs, img->dados[(y + j) * img->largura + x + i] >= media, 1);
}

int comprimir_ambtc(const ImagemPGM *img, const char *saida, int bloco, int bits) {
    if (!img || !img->dados || img->largura != img->altura || bloco < 4
        || bloco > img->largura || (bloco & (bloco - 1)) || bits < 1 || (bits > 8 && !(bits == ADAPTATIVO && bloco == 4)))
        return 0;
    int lado = img->largura;
    if (lado != 128 && lado != 256 && lado != 512 && lado != 1024) return 0;
    Bitstream *bs = abrir_bitstream_escrita(saida);
    if (!bs) return 0;
    escrever_bits(bs, expoente(lado), 8);
    escrever_bits(bs, expoente(bloco), 8);
    escrever_bits(bs, bits, 8);
    if (bits == ADAPTATIVO) {
        int ok = adaptativo(bs, img);
        return fechar_bitstream_escrita(bs) && ok;
    }
    for (int y = 0; y < lado && !bs->erro; y += bloco)
        for (int x = 0; x < lado && !bs->erro; x += bloco)
            codificar_bloco(bs, img, x, y, bloco, bits);
    return fechar_bitstream_escrita(bs);
}
