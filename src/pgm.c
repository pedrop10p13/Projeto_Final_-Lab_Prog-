/****************************************************************************************************************************/
/* Alunos: Claudio Igor Garcês Cariolano, Pedro Vinicius da Silva Gonçalves, Davi Guilherme Alencar e Miguel Silveira Sales */
/* Matriculas: 20261045050060, 20261045050590, 20261045050086, 20261045050256                                               */
/* Avaliacao 04: Trabalho Final                                                                                             */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira                                                                               */
/* Compilador: gcc 13.2.0                                                                                                   */
/****************************************************************************************************************************/

#include "pgm.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

ImagemPGM *criar_pgm(int lado, int maxval) {
    if ((lado != 128 && lado != 256 && lado != 512 && lado != 1024)
        || maxval < 1 || maxval > 255) return NULL;
    ImagemPGM *img = malloc(sizeof *img);
    if (!img) return NULL;
    img->largura = img->altura = lado;
    img->maxval = maxval;
    img->dados = malloc((size_t)lado * lado);
    if (!img->dados) {
        free(img);
        return NULL;
    }
    return img;
}

void liberar_pgm(ImagemPGM *img) {
    if (img) free(img->dados);
    free(img);
}

static int numero(FILE *f) {
    int c, valor = 0;
    do {
        c = fgetc(f);
        if (c == '#')
            while (c != '\n' && c != EOF) c = fgetc(f);
    } while (isspace(c));
    if (!isdigit(c)) return -1;
    do {
        valor = 10 * valor + c - '0';
        if (valor > 1024) return -1;
        c = fgetc(f);
    } while (isdigit(c));
    if (c != EOF && !isspace(c) && c != '#') return -1;
    if (c != EOF) ungetc(c, f);
    return valor;
}

ImagemPGM *ler_pgm(const char *caminho) {
    FILE *f = fopen(caminho, "rb");
    if (!f) return NULL;
    ImagemPGM *img = NULL;
    if (fgetc(f) != 'P') goto fim;
    int tipo = fgetc(f);
    if ((tipo != '2' && tipo != '5') || !isspace(fgetc(f))) goto fim;
    int largura = numero(f);
    int altura = numero(f);
    int maxval = numero(f);
    if (largura != altura) goto fim;
    if (tipo == '5') {
        int sep = fgetc(f);
        if (!isspace(sep)) goto fim;
        if (sep == '\r') {
            int c = fgetc(f);
            if (c != '\n' && c != EOF) ungetc(c, f);
        }
    }
    img = criar_pgm(largura, maxval);
    if (!img) goto fim;
    if (tipo == '5' && maxval == 255) {
        size_t n = (size_t)largura * altura;
        if (fread(img->dados, 1, n, f) != n) {
            liberar_pgm(img);
            img = NULL;
        }
        goto fim;
    }
    for (int i = 0; i < largura * altura; i++) {
        int pixel;
        if (tipo == '5') {
            pixel = fgetc(f);
        } else {
            pixel = numero(f);
        }
        if (pixel < 0 || pixel > maxval) {
            liberar_pgm(img);
            img = NULL;
            break;
        }
        img->dados[i] = (unsigned char)pixel;
    }
fim:
    fclose(f);
    return img;
}

int salvar_pgm(const char *caminho, const ImagemPGM *img) {
    if (!img || !img->dados) return 0;
    FILE *f = fopen(caminho, "wb");
    if (!f) return 0;
    size_t n = (size_t)img->largura * img->altura;
    int ok = fprintf(f, "P5\n%d %d\n%d\n", img->largura, img->altura, img->maxval) > 0
             && fwrite(img->dados, 1, n, f) == n;
    return fclose(f) == 0 && ok;
}
