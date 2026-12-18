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
    assert(comprimir_ambtc(img, bin, 4, ADAPTATIVO));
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
    const unsigned char cab[] = {7,2,8};
    const unsigned char bloco[] = {194,25,0xc7,0x11};
    const unsigned char pixels[] = {194,194,25,25,25,194,194,194,25,25,25,194,25,25,25,194};
    FILE *f = fopen(bin, "wb");
    assert(f);
    fwrite(cab, 1, 3, f);
    for (int i = 0; i < 1024; i++) fwrite(bloco, 1, 4, f);
    assert(!fclose(f));
    ImagemPGM *img = descomprimir_ambtc(bin);
    assert(img && img->largura == 128 && img->altura == 128);
    for (int i = 0; i < 16384; i++)
        assert(img->dados[i] == pixels[(i / 128 % 4) * 4 + i % 4]);
    liberar_pgm(img);

    for (int e = 2; e <= 7; e++) {
        int n = 1 << e;
        Bitstream *bs = abrir_bitstream_escrita(bin);
        assert(bs);
        escrever_bits(bs, 7, 8);
        escrever_bits(bs, e, 8);
        escrever_bits(bs, 7, 8);
        for (int y = 0; y < 128; y += n) {
            for (int x = 0; x < 128; x += n) {
                escrever_bits(bs, 17, 7);
                escrever_bits(bs, 5, 7);
                for (int j = 0; j < n; j++)
                    for (int i = 0; i < n; i++)
                        escrever_bits(bs, (y + j + x + i) % 3 != 0, 1);
            }
        }
        assert(fechar_bitstream_escrita(bs));
        img = descomprimir_ambtc(bin);
        assert(img);
        for (int i = 0; i < 16384; i++) {
            int esperado_pixel = 35;
            if ((i / 128 + i % 128) % 3 == 0) {
                esperado_pixel = 11;
            }
            assert(img->dados[i] == esperado_pixel);
        }
        img->dados[0] = 10;
        assert(salvar_pgm(pgm, img));
        ImagemPGM *copia = ler_pgm(pgm);
        assert(copia && !memcmp(copia->dados, img->dados, 16384));
        liberar_pgm(copia);
        liberar_pgm(img);
    }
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
    fwrite(cab, 1, 3, f);
    fwrite(bloco, 1, 4, f);
    fclose(f);
    assert(!descomprimir_ambtc(bin));
    f = fopen(bin, "wb");
    assert(f);
    fputs("XYZ", f);
    fclose(f);
    assert(!descomprimir_ambtc(bin));
    img = ler_pgm("4.1.01.pgm");
    assert(img && img->largura == 256);
    const long tamanhos[] = {16387, 15363};
    const long erros[] = {1921643, 1704731};
    for (int i = 0; i < 2; i++) {
        assert(comprimir_ambtc(img, bin, 4, 8 - i));
        f = fopen(bin, "rb");
        assert(f && !fseek(f, 0, SEEK_END));
        assert(ftell(f) == tamanhos[i]);
        fclose(f);
        ImagemPGM *rec = descomprimir_ambtc(bin);
        assert(rec);
        long erro = 0;
        for (int j = 0; j < 65536; j++) {
            int d = img->dados[j] - rec->dados[j];
            erro += d * d;
        }
        assert(erro == erros[i]);
        liberar_pgm(rec);
    }
    assert(comprimir_ambtc(img, bin, 4, ADAPTATIVO));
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
    assert(erro_auto < erros[1]);
    liberar_pgm(auto_img);
    assert(!comprimir_ambtc(img, bin, 8, ADAPTATIVO));
    memset(img->dados, 128, 65536);
    assert(comprimir_ambtc(img, bin, 4, ADAPTATIVO));
    auto_img = descomprimir_ambtc(bin);
    assert(auto_img && !memcmp(img->dados, auto_img->dados, 65536));
    liberar_pgm(auto_img);
    Bitstream *corrompido = abrir_bitstream_escrita(bin);
    assert(corrompido);
    escrever_bits(corrompido, 7, 8);
    escrever_bits(corrompido, 2, 8);
    escrever_bits(corrompido, ANTERIOR, 8);
    escrever_bits(corrompido, 7, 3);
    escrever_bits(corrompido, 0, 24);
    escrever_bits(corrompido, 43046721u, 26);
    assert(fechar_bitstream_escrita(corrompido));
    assert(!descomprimir_ambtc(bin));
    liberar_pgm(img);
    remove(bin);
    remove(pgm);
    testar_padrao(128, 0);
    testar_padrao(512, 1);
    testar_padrao(1024, 1);
    puts("Testes AMBTC OK");
    return 0;
}
