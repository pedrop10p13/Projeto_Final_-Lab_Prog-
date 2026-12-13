/****************************************************************************************************************************/
/* Alunos: Claudio Igor Garcês Cariolano, Pedro Vinicius da Silva Gonçalves, Davi Guilherme Alencar e Miguel Silveira Sales */
/* Matriculas: 20261045050060, 20261045050590, 20261045050086, 20261045050256                                               */
/* Avaliacao 04: Trabalho Final                                                                                             */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira                                                                               */
/* Compilador: gcc 13.2.0                                                                                                   */
/****************************************************************************************************************************/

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
