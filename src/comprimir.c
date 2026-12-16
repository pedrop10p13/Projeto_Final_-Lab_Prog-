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
    Amostras s;
    for (int i = 0; i < 17; i++) {
        s.soma[i] = 0;
        s.mapa[i] = 0;
    }
    for (int i = 0; i < 16; i++) s.ordem[i] = 0;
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

typedef struct {
    Dupla normal, precisa;
    int unico, erro_u, tons[3], erro3, modo;
    unsigned mapa3;
} Bloco;

static void tripla(const Amostras *s, Bloco *b) {
    int melhor = 0, i1 = 0, i2 = 0;
    for (int i = 1; i < 15; i++) {
        int baixo = tom(s->soma[i], i, 7);
        int base = custo(s->soma[i], i, baixo);
        for (int j = i+1; j < 16; j++) {
            int meio = s->soma[j] - s->soma[i];
            int fim = s->soma[16] - s->soma[j];
            int medio = tom(meio, j-i, 7);
            int alto = tom(fim, 16-j, 7);
            int erro = base + custo(meio, j-i, medio) + custo(fim, 16-j, alto);
            if (!i1 || erro < melhor) {
                melhor = erro;
                i1 = i;
                i2 = j;
                b->tons[0] = baixo;
                b->tons[1] = medio;
                b->tons[2] = alto;
            }
        }
    }
    b->erro3 = melhor;
    unsigned indice[16];
    for (int i = 0; i < 16; i++) indice[s->ordem[i]] = (i >= i1) + (i >= i2);
    for (int i = 0; i < 16; i++) b->mapa3 = 3 * b->mapa3 + indice[i];
}

enum { UNICO, NORMAL, PRECISO, TRIPLO };

static const int BITS_MODO[4] = { 10, 31, 35, 50 };

static int erro_modo(const Bloco *b, int modo) {
    if (modo == UNICO) return b->erro_u;
    if (modo == NORMAL) return b->normal.erro;
    if (modo == PRECISO) return b->precisa.erro;
    return b->erro3;
}

static int blocos_melhores(const Bloco *b, double lambda) {
    double melhor = 1e30;
    int m_melhor = UNICO;
    for (int m = 0; m < 4; m++) {
        double j = (double)erro_modo(b, m) + lambda * BITS_MODO[m];
        if (j < melhor) {
            melhor = j;
            m_melhor = m;
        }
    }
    return m_melhor;
}

static int total_bits_blocos(Bloco *blocos, int n, double lambda) {
    int total = 24;
    for (int i = 0; i < n; i++) {
        blocos[i].modo = blocos_melhores(&blocos[i], lambda);
        total += BITS_MODO[blocos[i].modo];
    }
    return total;
}

typedef struct { int id, modo, ganho, bits; } Opcao;

static int comparar_up(const void *x, const void *y) {
    const Opcao *a = x, *b = y;
    double ra = (double)a->ganho / a->bits;
    double rb = (double)b->ganho / b->bits;
    if (rb > ra) return 1;
    if (rb < ra) return -1;
    return a->id - b->id;
}

static void gravar(Bitstream *bs, const Bloco *b) {
    switch (b->modo) {
        case NORMAL:
            escrever_bits(bs, 0, 1);
            escrever_dupla(bs, b->normal, 7);
            break;
        case UNICO:
            escrever_bits(bs, 2, 2);
            escrever_bits(bs, b->unico, 8);
            break;
        case PRECISO:
            escrever_bits(bs, 6, 3);
            escrever_dupla(bs, b->precisa, 8);
            break;
        case TRIPLO:
            escrever_bits(bs, 7, 3);
            for (int i = 0; i < 3; i++) escrever_bits(bs, b->tons[i] >> 1, 7);
            escrever_bits(bs, b->mapa3, 26);
    }
}

static int adaptativo(Bitstream *bs, const ImagemPGM *img) {
    int lado = img->largura, n = lado * lado / 16;
    int orcamento = 2 * lado * lado;
    Bloco *blocos = calloc(n, sizeof *blocos);
    Opcao *op = malloc(3 * n * sizeof *op);
    if (!blocos || !op) {
        free(blocos);
        free(op);
        return 0;
    }
    for (int i = 0; i < n; i++) {
        Amostras s = ordenar(img, (4*i) % lado, (4*i / lado) * 4);
        Bloco *b = &blocos[i];
        int menor = s.soma[1];
        int maior = s.soma[16] - s.soma[15];
        if (menor == maior) {
            b->unico = menor;
            b->erro_u = custo(s.soma[16], 16, menor);
            b->normal = (Dupla){menor, menor, b->erro_u, 65535u};
            b->precisa = b->normal;
            b->erro3 = b->erro_u;
            b->modo = UNICO;
            continue;
        }
        b->normal = dupla(&s, 7);
        b->precisa = dupla(&s, 8);
        b->unico = tom(s.soma[16], 16, 8);
        b->erro_u = custo(s.soma[16], 16, b->unico);
        tripla(&s, b);
    }

    double lo = 0.0, hi = 1e7;
    for (int it = 0; it < 45; it++) {
        double mid = 0.5 * (lo + hi);
        if (total_bits_blocos(blocos, n, mid) > orcamento) lo = mid;
        else hi = mid;
    }
    int usados = total_bits_blocos(blocos, n, hi);
    int saldo = orcamento - usados;

    int qtd = 0;
    for (int i = 0; i < n; i++) {
        Bloco *b = &blocos[i];
        int e0 = erro_modo(b, b->modo);
        int b0 = BITS_MODO[b->modo];
        for (int m = b->modo + 1; m < 4; m++) {
            int e1 = erro_modo(b, m);
            int extra = BITS_MODO[m] - b0;
            if (extra > 0 && extra <= saldo && e0 > e1) {
                op[qtd++] = (Opcao){i, m, e0 - e1, extra};
            }
        }
    }
    qsort(op, qtd, sizeof *op, comparar_up);
    for (int i = 0; i < qtd; i++) {
        Bloco *b = &blocos[op[i].id];
        int e0 = erro_modo(b, b->modo);
        int e1 = erro_modo(b, op[i].modo);
        int extra = BITS_MODO[op[i].modo] - BITS_MODO[b->modo];
        if (extra > 0 && extra <= saldo && e0 > e1) {
            saldo -= extra;
            b->modo = op[i].modo;
        }
    }

    for (int i = 0; i < n && !bs->erro; i++) gravar(bs, &blocos[i]);
    free(blocos);
    free(op);
    return !bs->erro;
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
