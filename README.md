# AMBTC • IFCE Maracanaú

Laboratório de Programação • Avaliação 04 • 2026.2

O decoder e a biblioteca estão implementados. Falta validar a compilação e executar os testes. Encoder e avaliador são pontos de entrada provisórios que retornam erro até a implementação. O decoder independe deles.

## Compilar com GCC, ar e GNU Make

    make
    make test
    ./decoder saida.bin reconstruida.pgm

No PowerShell use .\decoder.exe e, se necessário, mingw32-make. O teste gera os arquivos reservados teste_local.bin e teste_local.pgm na raiz e os remove ao concluir. Não use NDEBUG. Os testes usam bytes conhecidos da figura 3, blocos até 128×128, tons de 7 bits, P2 com comentários, P5 e entradas inválidas.

Sem Make, na raiz do projeto:

    gcc -std=c11 -Wall -Wextra -Iinclude -c src/pgm.c src/bitstream.c src/btc.c apps/decoder.c tests/teste.c
    gcc decoder.o pgm.o bitstream.o btc.o -o decoder
    gcc teste.o pgm.o bitstream.o btc.o -o teste
    .\teste.exe

## Onde trabalhar

- Cláudio e Pedro mantêm apps/decoder.c, src/btc.c, src/pgm.c, src/bitstream.c, include/ e tests/teste.c.
- Davi e Miguel podem dividir os próximos dois itens. Para compilar os três programas use make equipe.
- Encoder: substituir o main de apps/encoder.c e implementar comprimir_ambtc em src/comprimir.c conforme include/btc.h. Receber entrada.pgm saida.bin [bloco] [bits]. Usar ler_pgm, validar argumentos e liberar_pgm. Retornar 1 na função em sucesso e 0 em erro. No main, retornar 0 em sucesso.
- Avaliador: substituir o main de apps/avaliador.c. Receber original.pgm reconstruida.pgm saida.bin. Comparar dimensões, calcular MSE, PSNR e bpp incluindo cabeçalho. Usar ler_cabecalho para recuperar parâmetros e acrescentar ao resultados.csv uma linha por imagem, sem vírgulas nos campos e com ponto decimal.

    imagem,largura,altura,bytes,bpp,mse,psnr,parametros

## Contrato do encoder

O AMBTC de referência usa 4×4 e 8 bits por tom. Para cada bloco, bit 1 significa pixel maior ou igual à média. Calcular a média arredondada de cada grupo, repetindo o tom no grupo vazio. Para precisão reduzida, gravar tom >> (8 - bits). Escrever o mapa um bit por vez com escrever_bits, sem alinhar blocos. Conferir o retorno de fechar_bitstream_escrita. O decoder usa maxval 255 e valores brutos de entrada. Para maxval menor a escala visual pode mudar.

## Como explicar o decoder

1. O arquivo começa com três bytes sem sinal. São expoente do lado, expoente do bloco e bits por tom. Por exemplo, 07 02 08 em hexadecimal indica 128×128, bloco 4×4 e 8 bits. Antes dos deslocamentos, valide expoentes de imagem 7 a 10, bloco de 2 até o expoente do lado e precisão de 1 a 8.
2. Percorra blocos por linhas. Leia tom alto e baixo nessa ordem, seguidos de um bit por pixel, começando pelo mais significativo. Não há alinhamento entre blocos. Somente o último byte recebe zeros à direita.
3. Para cada pixel no bloco, escreva o tom alto se o bit for 1 e o baixo se for 0. O índice linear é (y + dy) × lado + x + dx. Um mapa de 8×8 tem 64 bits. Consumir um por vez elimina a dependência da largura de unsigned int.
4. Na figura 3, a média 98,75 separa sete pixels altos e nove baixos. Os tons são 194 e 25. O mapa C7 11 começa com 1100, portanto a primeira linha é 194, 194, 25, 25. Os bytes do primeiro bloco são C2 19 C7 11.
5. Um fim inesperado de arquivo marca erro no fluxo, pois um bit zero também pode ser um dado válido. Em falha, libere a imagem e feche o fluxo. O formato não tem checksum e algumas alterações de conteúdo podem passar despercebidas.

## Evolução e competição

| Versão | Mudança | bpp máximo oficial | PSNR médio oficial |
|---|---|---|---|
| Referência | 4×4, 8 bits por tom | pendente | pendente |
| A | 4×4, 7 bits por tom | pendente | pendente |
| Experimento | 4×4, 6 bits por tom | pendente | pendente |

O tamanho previsto em bytes é 3 + teto(blocos × (bloco² + 2 × bits) / 8). Para 128×128, a referência ocupa 4099 bytes, ou 2,00146484375 bpp. Com 7 bits, são 3843 bytes ou 1,87646484375 bpp. São cálculos teóricos. A categoria B exige até 1 bpp e o mapa sozinho já consome 1 bpp. Uma próxima experiência seria usar um bit de modo e omitir o mapa em blocos quase uniformes, medindo a taxa total em cada imagem.

Antes da entrega, preencher identificação e versão do compilador nos fontes. Executar as imagens oficiais, registrar uma linha por imagem no CSV, preservar binários e reconstruções e atualizar a tabela, o commit e a planilha com bpp máximo, PSNR médio, hash e uso de IA. Prazo da competição em 13/12/2026 às 23h59.

## Declaração de uso de IA

ChatGPT (Codex, GPT-6) auxiliou na organização do projeto, revisão dos trechos enviados por Pedro, geração das interfaces, biblioteca, decoder, testes, arquivos de compilação, documentação e pontos de entrada provisórios. A equipe ainda precisa registrar a verificação, adaptações e demais ferramentas utilizadas.

Exemplos de pedidos: “Organize tudo para que eu clone o repositorio do projeto” e “organize esse repositorio com as nossas implementações”.
