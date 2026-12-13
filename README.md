# AMBTC • IFCE Maracanaú • 2026.2

## Categoria A • modo adaptativo

    make test
    ./encoder 4.1.01.pgm auto.bin 4 auto
    ./decoder auto.bin auto.pgm
    ./avaliador 4.1.01.pgm auto.pgm auto.bin

O avaliador acrescenta linhas ao CSV do diretório atual. Para comparar rodadas, use diretórios separados. O modo auto exige blocos de 4×4 e usa o valor 128 no terceiro byte do cabeçalho. Os modos 4 8 e 4 7 continuam disponíveis.

| Prefixo | Conteúdo | Bits com prefixo |
|---|---|---:|
| 0 | Dois tons de 7 bits e mapa binário | 31 |
| 10 | Um tom de 8 bits | 10 |
| 110 | Dois tons de 8 bits e mapa binário | 35 |
| 111 | Três tons de 8 bits e mapa ternário | 53 |

O encoder ordena os pixels e testa todos os cortes contíguos em dois ou três grupos. Para três tons, grava as médias em ordem crescente. Cada pixel é um dígito de base 3. Os 16 dígitos formam um número menor que 3 elevado a 16 (43.046.721), que cabe em 26 bits. O decoder recupera os índices do último para o primeiro por resto e divisão por 3.

Com N blocos, o teto é 32N bits. O plano inicial de 31N bits deixa N − 24 bits após o cabeçalho. Um bloco de tom único que não piora o erro economiza mais 21 bits. O encoder ordena as alternativas pela redução do erro quadrático por bit adicional e só aceita as que cabem no saldo. Essa escolha gulosa não garante o ótimo global. O limite é múltiplo de 8, então completar o último byte com zeros não ultrapassa o teto.

### Experimento USC-SIPI Miscellaneous

39 imagens convertidas para PGM com cinza arredondado de 0,299R + 0,587G + 0,114B. A versão do repositório de 4.1.01.pgm tem pixels diferentes. Não misture as bases.

| Modo | bpp máximo nas 39 | PSNR médio nas mesmas 38 imagens finitas |
|---|---:|---:|
| 4 7 | 1,8753662109 | 33,49 dB |
| 4 auto | 2,0000000000 | 35,94 dB |

O modo auto melhorou as 39 imagens. O CSV integral mantém ruler.512.pgm com MSE zero e PSNR infinito. A média das 38 exclui esse arquivo dos dois modos apenas para análise. Confirmar com o professor o critério para a planilha oficial.

## Compilar e reproduzir

Use GCC, ar e GNU Make na raiz. No Windows, substitua make por mingw32-make se necessário. Use nomes distintos para a entrada, o binário e a reconstrução.

    make
    make test
    ./encoder 4.1.01.pgm saida.bin 4 7
    ./decoder saida.bin reconstruida.pgm
    ./avaliador 4.1.01.pgm reconstruida.pgm saida.bin

Use 4 8 para a referência (padrão). O teste usa teste_local.bin e teste_local.pgm, nomes reservados. Não use NDEBUG. Os testes cobrem a figura 3, P2 e P5, blocos grandes, falhas de leitura e erro total esperado da amostra em ambos os modos.

O avaliador compara a reconstrução com o binário, mede o arquivo inteiro e acrescenta uma linha a resultados.csv. Arquive o CSV antes de mudar de rodada. MSE zero produz PSNR infinito. A entrada aceita P2/P5 quadrado com lado 128, 256, 512 ou 1024 e maxval de 1 a 255. A escala é de amostras brutas e o decoder grava maxval 255.

## Categoria A

A referência separa os grupos pela média do bloco. Para 4×4 com 7 bits, o encoder ordena os índices dos pixels, testa um grupo único e os 15 cortes possíveis. Cada grupo de n pixels com soma S usa o código inteiro S dividido por 2n, descartando a fração. O decoder reconstrói o ímpar 2 × código + 1 mais próximo da média, escolhendo o maior em empates. A soma dos quadrados dos pixels é constante. Assim, para comparar cortes, basta somar t × (n × t − 2 × S) de cada grupo, onde t é o tom reconstruído. O mapa mantém a posição original dos pixels.

São 30 bits por bloco. Com 3 bytes de cabeçalho, bpp = 1,875 + 24/lado². O pior caso é 1,87646484375 bpp. O formato não atende à categoria B porque o mapa já consome 1 bpp por si só.

### Evolução na amostra 4.1.01.pgm

Simulação independente, pendente de confirmação pelos executáveis C. A imagem tem 256×256 pixels. A coluna de bytes inclui o cabeçalho.

| Configuração | Bytes | bpp | PSNR (dB) |
|---|---:|---:|---:|
| Referência 4×4, 8 bits | 16387 | 2,000366 | 33,46 |
| 4×4, 7 bits e corte otimizado | 15363 | 1,875366 | 33,98 |

### Evolução oficial

| Commit | Melhoria | bpp máximo | PSNR médio |
|---|---|---:|---:|
| Pendente | 4×4, 7 bits e corte otimizado | — | — |

## Como explicar o decoder em modo fixo

1. O arquivo começa com três bytes sem sinal. São expoente do lado, expoente do bloco e bits por tom. Por exemplo, 07 02 08 em hexadecimal indica 128×128, bloco 4×4 e 8 bits. Antes dos deslocamentos, valide expoentes de imagem 7 a 10, bloco de 2 até o expoente do lado e precisão de 1 a 8.
2. Percorra blocos por linhas. Leia tom alto e baixo nessa ordem, seguidos de um bit por pixel, começando pelo mais significativo. Não há alinhamento entre blocos. Somente o último byte recebe zeros à direita.
3. Para cada pixel no bloco, escreva o tom alto se o bit for 1 e o baixo se for 0. O índice linear é (y + dy) × lado + x + dx. Um mapa de 8×8 tem 64 bits. Consumir um por vez elimina a dependência da largura de unsigned int.
4. Na figura 3, a média 98,75 separa sete pixels altos e nove baixos. Os tons são 194 e 25. O mapa C7 11 começa com 1100, portanto a primeira linha é 194, 194, 25, 25. Os bytes do primeiro bloco são C2 19 C7 11.
5. Um fim inesperado de arquivo marca erro no fluxo, pois um bit zero também pode ser um dado válido. Em falha, libere a imagem e feche o fluxo. O formato não tem checksum e algumas alterações de conteúdo podem passar despercebidas.

Antes da entrega, preencher identificação e versão do compilador nos fontes. Executar as imagens oficiais, registrar uma linha por imagem no CSV, preservar binários e reconstruções e atualizar a tabela, o commit e a planilha com bpp máximo, PSNR médio, hash e uso de IA. Prazo da competição em 13/12/2026 às 23h59.

## Declaração de uso de IA

ChatGPT (Codex, GPT-6) auxiliou na organização do projeto, revisão dos trechos enviados por Pedro, geração das interfaces, biblioteca, decoder, testes, arquivos de compilação, documentação e pontos de entrada provisórios. A equipe ainda precisa registrar a verificação, adaptações e demais ferramentas utilizadas.

Exemplos de pedidos: “Organize tudo para que eu clone o repositorio do projeto” e “organize esse repositorio com as nossas implementações”.

A revisão com ChatGPT (Codex) incluiu apps/encoder.c, apps/avaliador.c, src/comprimir.c, src/btc.c, src/pgm.c, tests/teste.c, README e Makefile. Pedido adicional “faça uma revisão completa do codigo (da minnha parte e dos meus amigos) elimine elementos desnecessarios e otimize”. A simulação independente forneceu valores esperados para os testes. A equipe deve registrar as verificações efetivamente executadas antes da entrega.

ChatGPT (Codex) também auxiliou na implementação e validação do modo adaptativo em src/comprimir.c, src/btc.c, include/btc.h, apps/encoder.c, apps/avaliador.c e tests/teste.c. A verificação assistida incluiu GCC 16.2, testes automatizados e comparação de pixels e bytes nas 39 imagens. A equipe deve registrar a própria revisão.
