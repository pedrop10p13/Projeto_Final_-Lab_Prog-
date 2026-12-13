#include <stdio.h>
#include "pgm.h"

#define TAM 4

int main(int argc, char *argv[]) {
    ImagemPGM *img;

    unsigned char bloco[TAM][TAM];

    int soma;
    double media;

    if (argc != 2) {
        puts("Uso: encoder.exe imagem.pgm");
        return 1;
    }

    img = ler_pgm(argv[1]);

    if (img == NULL) {
        puts("Erro ao abrir a imagem.");
        return 1;
    }

    if (img->largura % TAM != 0 || img->altura % TAM != 0) {
        puts("As dimensoes da imagem devem ser multiplas de 4.");
        liberar_pgm(img);
        return 1;
    }

    for (int y_bloco = 0; y_bloco < TAM; y_bloco += TAM) {
        for (int x_bloco = 0; x_bloco < TAM; x_bloco += TAM) {

            soma = 0;

            for (int y = 0; y < TAM; y++) {
                for (int x = 0; x < TAM; x++) {

                    int posicao = (y_bloco + y) * img->largura + (x_bloco + x);

                    bloco[y][x] = img->dados[posicao];

                    soma += bloco[y][x];
                }
            }

            media = (double) soma / (TAM * TAM);

            puts("\nBloco:");

            for (int y = 0; y < TAM; y++) {
                for (int x = 0; x < TAM; x++) {
                    printf("%3u ", (unsigned) bloco[y][x]);
                }
                printf("\n");
            }

            printf("Soma: %d\n", soma);
            printf("Media: %.2f\n", media);
        }
    }

    liberar_pgm(img);

    return 0;
}
