/****************************************************************************************************************************/
/* Alunos: Claudio Igor Garcês Cariolano, Pedro Vinicius da Silva Gonçalves, Davi Guilherme Alencar e Miguel Silveira Sales */
/* Matriculas: 20261045050060, 20261045050590, 20261045050086, 20261045050256                                               */
/* Avaliacao 04: Trabalho Final                                                                                             */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira                                                                               */
/* Compilador: gcc 13.2.0                                                                                                   */
/****************************************************************************************************************************/

#include "btc.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static void testar_padrao(int lado, int com_ruido) {
    ImagemPGM *img = criar_pgm(lado, 255);
    assert(img);
    srand(42);
    for (int y = 0; y < lado; y++) {
        for (int x = 0; x < lado; x++) {
            int pixel = 255 * x / (lado - 1);
            if (y < lado / 2 && x % 19 < 3) pixel = 0;
            if (com_ruido && rand() % 20 == 0) pixel = rand() % 2 * 255;
            img->dados[y * lado + x] = (unsigned char)pixel;
        }
    }
    const char *bin = "teste_padrao.bin";
    assert(comprimir_ambtc(img, bin, 8, ADAPTATIVO));
    FILE *f = fopen(bin, "rb");
    assert(f && fseek(f, 0, SEEK_END) == 0);
    long bytes = ftell(f);
    assert(bytes > 0 && bytes <= lado * lado / 4);
    fclose(f);
    ImagemPGM *rec = descomprimir_ambtc(bin);
    assert(rec && rec->largura == lado && rec->altura == lado);
    long erro = 0;
    for (int i = 0; i < lado * lado; i++)
        erro += abs(img->dados[i] - rec->dados[i]);
    assert(erro < 20L * lado * lado);
    liberar_pgm(rec);
    liberar_pgm(img);
    remove(bin);
}

int main(void) {
    const char *bin = "teste_local.bin";
    const char *pgm = "teste_local.pgm";
    ImagemPGM *img = criar_pgm(128, 255);
    assert(img);
    memset(img->dados, 10, 16384);
    assert(salvar_pgm(pgm, img));
    ImagemPGM *copia = ler_pgm(pgm);
    assert(copia && !memcmp(copia->dados, img->dados, 16384));
    liberar_pgm(copia);
    liberar_pgm(img);
    FILE *f;
    f = fopen(pgm, "wb");
    assert(f);
    fprintf(f, "P2\n# teste\n128 128\n255\n");
    for (int i = 0; i < 2048; i++) fprintf(f, "1 2 3 4 5 6 7 8 # linha\n");
    fclose(f);
    img = ler_pgm(pgm);
    assert(img && img->dados[16383] == 8);
    liberar_pgm(img);
    f = fopen(bin, "wb");
    assert(f);
    const unsigned char vazio[] = {7, 3, DCT_PREFIXO, 0, 100};
    fwrite(vazio, 1, sizeof vazio, f);
    for (int i = 0; i < 64; i++) fputc(0xaa, f);
    fclose(f);
    img = descomprimir_ambtc(bin);
    assert(img);
    for (int i = 0; i < 16384; i++) assert(img->dados[i] == 128);
    liberar_pgm(img);

    f = fopen(bin, "wb");
    assert(f);
    const unsigned char curto[] = {7, 3, DCT_ARITMETICA, 0, 100};
    fwrite(curto, 1, sizeof curto, f);
    fclose(f);
    assert(!descomprimir_ambtc(bin));
    img = ler_pgm("4.1.01.pgm");
    assert(img && img->largura == 256);
    assert(comprimir_ambtc(img, bin, 8, ADAPTATIVO));
    f = fopen(bin, "rb");
    assert(f && !fseek(f, 0, SEEK_END) && ftell(f) <= 16384);
    fclose(f);
    ImagemPGM *auto_img = descomprimir_ambtc(bin);
    assert(auto_img);
    long erro_auto = 0;
    for (int j = 0; j < 65536; j++) {
        int d = img->dados[j] - auto_img->dados[j];
        erro_auto += d * d;
    }
    assert(erro_auto < 4L * 65536);
    liberar_pgm(auto_img);

    memset(img->dados, 128, 65536);
    assert(comprimir_ambtc(img, bin, 8, ADAPTATIVO));
    auto_img = descomprimir_ambtc(bin);
    assert(auto_img && !memcmp(img->dados, auto_img->dados, 65536));
    liberar_pgm(auto_img);
    f = fopen(bin, "ab");
    assert(f);
    fputc(0, f);
    fclose(f);
    assert(!descomprimir_ambtc(bin));
    liberar_pgm(img);
    remove(bin);
    remove(pgm);
    testar_padrao(128, 0);
    testar_padrao(512, 1);
    testar_padrao(1024, 1);
    puts("Testes DCT OK");
    return 0;
}
