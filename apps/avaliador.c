/****************************************************************************************************************************/
/* Alunos: Claudio Igor Garcês Cariolano, Pedro Vinicius da Silva Gonçalves, Davi Guilherme Alencar e Miguel Silveira Sales */
/* Matriculas: 20261045050060, 20261045050590, 20261045050086, 20261045050256                                               */
/* Avaliacao 04: Trabalho Final                                                                                             */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira                                                                               */
/* Compilador: gcc 13.2.0                                                                                                   */
/****************************************************************************************************************************/

#include "btc.h"
#include <math.h>
#include <string.h>

static int avaliar(const ImagemPGM *a, const ImagemPGM *b, const char *nome, const char *bin) {
    if (!a || !b || a->largura != b->largura || a->altura != b->altura) return 0;
    Bitstream *bs = abrir_bitstream_leitura(bin);
    if (!bs) return 0;
    Parametros p;
    long bytes = -1;
    if (ler_cabecalho(bs, &p) && p.lado == a->largura && !fseek(bs->arquivo, 0, SEEK_END))
        bytes = ftell(bs->arquivo);
    fechar_bitstream_leitura(bs);
    if (bytes < 0) return 0;
    ImagemPGM *dec = descomprimir_ambtc(bin);
    if (!dec) return 0;
    int igual = !memcmp(dec->dados, b->dados, (size_t)p.lado * p.lado);
    liberar_pgm(dec);
    if (!igual) return 0;
    int total = p.lado * p.lado;
    double erro = 0;
    for (int i = 0; i < total; i++) {
        double d = a->dados[i] - b->dados[i];
        erro += d * d;
    }
    double mse = erro / total;
    double psnr;
    if (mse == 0.0) {
        psnr = INFINITY;
    } else {
        psnr = 10.0 * log10(255.0 * 255.0 / mse);
    }
    double bpp = 8.0 * bytes / total;
    for (const char *s = nome; *s; s++)
        if (*s == '/' || *s == '\\') nome = s + 1;
    if (strpbrk(nome, ",\r\n")) return 0;
    FILE *csv = fopen("resultados.csv", "ab+");
    if (!csv) return 0;
    if (fseek(csv, 0, SEEK_END) || ftell(csv) < 0) {
        fclose(csv);
        return 0;
    }
    if (!ftell(csv)) fprintf(csv, "imagem,largura,altura,bytes,bpp,mse,psnr,parametros\n");
    char modo[32];
    if (p.bits == ADAPTATIVO) strcpy(modo, "modo=auto");
    else snprintf(modo, sizeof modo, "bits=%d", p.bits);
    fprintf(csv, "%s,%d,%d,%ld,%.10f,%.8f,%.8f,bloco=%d;%s\n",
            nome, p.lado, p.lado, bytes, bpp, mse, psnr, p.bloco, modo);
    int ok = !ferror(csv);
    if (fclose(csv) || !ok) return 0;
    printf("MSE: %.4f | PSNR: %.2f dB | bpp: %.10f\n", mse, psnr, bpp);
    return 1;
}

int main(int argc, char **argv) {
    if (argc != 4) {
        fprintf(stderr, "Uso: %s original.pgm reconstruida.pgm saida.bin\n", argv[0]);
        return 1;
    }
    ImagemPGM *a = ler_pgm(argv[1]);
    ImagemPGM *b = ler_pgm(argv[2]);
    int ok = avaliar(a, b, argv[1], argv[3]);
    liberar_pgm(a);
    liberar_pgm(b);
    if (!ok) fprintf(stderr, "Confira entradas, dimensoes, nome sem virgulas, correspondencia do binario e escrita do CSV.\n");
    return !ok;
}
