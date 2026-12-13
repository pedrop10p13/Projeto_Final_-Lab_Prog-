/*********************************************************/
/* Alunos: Claudio, Pedro, Davi e Miguel (completar)      */
/* Matriculas: preencher                                 */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira             */
/* Compilador: preencher nome e versao                   */
/*********************************************************/

#include "btc.h"
#include <math.h>

int main(int argc , char* argv[]) {
    if(argc != 4){
        printf("faltam arquivos\n");
        return 1;
    }
    ImagemPGM *original = ler_pgm(argv[1]);
    if(original == NULL){
        printf("nao abri a imagem original\n");
        return 1;
    }
    
    ImagemPGM *reconstruida = ler_pgm(argv[2]);
    if(reconstruida == NULL){
        printf("nao abri a imagem reconstruida\n");
        liberar_pgm(original);
        return 1;
    }

    if(original->largura != reconstruida->largura){
        printf("imagens de tamanhos diferentes\n");
        liberar_pgm(original);
        liberar_pgm(reconstruida);
        return 1;
    }
    //validação de dados apenas, pai
    int total = original->largura * original->altura;
    double soma = 0;
    for(int i = 0 ; i < total ; i++){
        int diferenca = original->dados[i] - reconstruida->dados[i];
        soma += diferenca * diferenca;

    }

    //mse , tira as diferenças de cada pixel da imgem e soma seus quadrados e divide pelo total

    double mse = soma / total;
    printf("MSE: %.2f\n", mse);

    double psnr = INFINITY;
    if(mse > 0){
        psnr = 10 * log10(255.0 * 255.0 / mse);
    }
//pnsr compara o maior tom de cinza com o mse. quanto menor o erro maior os decibeis
    printf("PSNR: %.2f dB\n", psnr);

    FILE *arquivo = fopen(argv[3], "rb");
    if(arquivo == NULL){
        printf("não abri o bitstream\n");
        liberar_pgm(original);
        liberar_pgm(reconstruida);
        return 1;
    }
    fseek(arquivo, 0 , SEEK_END);
    long bytes = ftell(arquivo);
    fclose(arquivo);

    double bpp = 8.0 * bytes / total;
    printf("bytes: %ld, bpp: %.4f\n", bytes, bpp);

    Bitstream *bs = abrir_bitstream_leitura(argv[3]);
    Parametros p;
    if (bs == NULL || !ler_cabecalho(bs, &p)) {
        printf("cabecalho invalido\n");
        fechar_bitstream_leitura(bs);
        liberar_pgm(original);
        liberar_pgm(reconstruida);
        return 1;
    }
    fechar_bitstream_leitura(bs);
    printf("bloco: %d, bits: %d\n", p.bloco, p.bits);

    //bpp quantos bits o arquivo gasta em media pra cada pixel.

    FILE *csv = fopen("resultados.csv", "a");
    if (csv == NULL) {
        printf("nao abri o csv\n");
        liberar_pgm(original);
        liberar_pgm(reconstruida);
        return 1;
    }
    fseek(csv, 0, SEEK_END);
    if (ftell(csv) == 0) {
        fprintf(csv, "imagem,largura,altura,bytes,bpp,mse,psnr,parametros\n");
    }
    fprintf(csv, "%s,%d,%d,%ld,%.4f,%.2f,%.2f,bloco=%d;bits=%d\n",
            argv[1], original->largura, original->altura, bytes,
            bpp, mse, psnr, p.bloco, p.bits);
    fclose(csv);
    printf("linha gravada\n");

    //csv

    liberar_pgm(original);
    liberar_pgm(reconstruida);


    return 0;
}
