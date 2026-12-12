/*********************************************************/
/* Alunos: Claudio, Pedro, Davi e Miguel (completar)      */
/* Matriculas: preencher                                 */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira             */
/* Compilador: preencher nome e versao                   */
/*********************************************************/

#ifndef PGM_H
#define PGM_H

typedef struct {
    int largura, altura, maxval;
    unsigned char *dados;
} ImagemPGM;

ImagemPGM *criar_pgm(int lado, int maxval);
ImagemPGM *ler_pgm(const char *caminho);
int salvar_pgm(const char *caminho, const ImagemPGM *img);
void liberar_pgm(ImagemPGM *img);
#endif
