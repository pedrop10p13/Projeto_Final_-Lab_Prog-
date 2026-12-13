/*********************************************************/
/* Alunos: Claudio, Pedro, Davi e Miguel (completar)     */
/* Matriculas: preencher                                 */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: preencher nome e versao                   */
/*********************************************************/



#include <stdio.h>
#include "pgm.h"

#define TAM 4

int main(int argc, char *argv[])
{
    ImagemPGM *img;
    unsigned char bloco[TAM][TAM];

    if (argc != 2)
    {
        printf("Uso: encoder.exe imagem.pgm\n");
        return 1;
    }

    img = ler_pgm(argv[1]);

    if (img == NULL)
    {
        printf("Erro ao carregar a imagem.\n");
        return 1;
    }

    if (img->largura % TAM != 0 || img->altura % TAM != 0)
    {
        printf("Erro: dimensoes da imagem devem ser multiplas de 4.\n");
        liberar_pgm(img);
        return 1;
    }

    printf("Imagem: %d x %d\n", img->largura, img->altura);

    for (int y_bloco = 0; y_bloco < img->altura; y_bloco += TAM)
    {
        for (int x_bloco = 0; x_bloco < img->largura; x_bloco += TAM)
        {
            printf("\nBloco (%d, %d):\n", x_bloco / TAM, y_bloco / TAM);

            for (int y = 0; y < TAM; y++)
            {
                for (int x = 0; x < TAM; x++)
                {
                    int posicao = (y_bloco + y) * img->largura + (x_bloco + x);

                    bloco[y][x] = img->dados[posicao];

                    printf("%3u ", (unsigned) bloco[y][x]);
                }

                printf("\n");
            }
        }
    }

    liberar_pgm(img);

    return 0;
}
