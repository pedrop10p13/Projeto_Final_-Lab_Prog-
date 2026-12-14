# Compressão de imagens PGM com AMBTC

Trabalho final de Laboratório de Programação do IFCE, campus Maracanaú, semestre 2026.2.

**Equipe:** Cláudio Igor Garcês Cariolano, Pedro Vinicius da Silva Gonçalves, Davi Guilherme Alencar e Miguel Silveira Sales.

Escolhemos a categoria A, em que cada imagem comprimida pode ocupar, no máximo, **2 bits por pixel (bpp)**. Com a imagem de exemplo do repositório, nossa primeira versão passou do limite por apenas três bytes. Eram justamente os três bytes do cabeçalho que o decodificador precisa para reconstruir a imagem.

Para resolver isso, começamos reduzindo a quantidade de bits por tom. Depois, percebemos que podíamos aproveitar melhor o espaço disponível se cada bloco usasse uma quantidade diferente de bits. Foi assim que chegamos ao modo `auto`.

## Como executar

Usamos C11, GCC, GNU Make e `ar`. Na raiz do projeto, compile os programas e rode os testes. No Windows com MinGW, os comandos são:

```powershell
mingw32-make
mingw32-make test
```

Se tudo estiver certo, a última linha será `Testes AMBTC OK`. Para testar o modo adaptativo com a imagem que acompanha o projeto, execute:

```powershell
.\encoder.exe 4.1.01.pgm saida.bin 4 auto
.\decoder.exe saida.bin reconstruida.pgm
.\avaliador.exe 4.1.01.pgm reconstruida.pgm saida.bin
```

No Linux, use `make` e `make test`. Para executar os programas, use `./encoder`, `./decoder` e `./avaliador` com os mesmos argumentos.

O codificador gera o arquivo `saida.bin`. O decodificador usa apenas esse arquivo para criar `reconstruida.pgm`. Por fim, o avaliador confere se a reconstrução corresponde ao binário, compara os pixels com os da imagem original e mede o tamanho do arquivo comprimido.

Para a amostra do repositório, o resultado esperado é:

```text
MSE: 17.6048 | PSNR: 35.67 dB | bpp: 2.0000000000
```

Cada execução do avaliador acrescenta uma linha ao `resultados.csv` da pasta atual. Para comparar rodadas sem misturar os dados, guarde o CSV anterior ou execute cada rodada em uma pasta separada.

### Como testar outras imagens

Aceitamos imagens PGM em texto (P2) ou em binário (P5), quadradas, com lado de 128, 256, 512 ou 1024 pixels. O valor máximo declarado no cabeçalho deve estar entre 1 e 255. A saída é P5 com máximo 255. Se a entrada usar uma escala menor, os valores são processados sem reescalonamento, o que pode alterar a aparência da imagem.

Os dois últimos argumentos do codificador indicam o lado do bloco e a quantidade de bits por tom. Se forem omitidos, o programa usa `4 8`. No modo fixo, o lado do bloco deve ser uma potência de dois entre 4 e o lado da imagem, e a precisão pode variar de 1 a 8 bits. O modo `auto` usa blocos de 4 × 4.

## O que mudou entre as versões

No AMBTC de referência, calculamos a média dos 16 pixels de cada bloco. Os pixels com intensidade maior ou igual à média formam o grupo claro e os demais formam o grupo escuro. Guardamos a média arredondada de cada grupo e um mapa de 16 bits que indica qual tom usar em cada posição.

Com dois tons de 8 bits e o mapa, cada bloco ocupa 32 bits. Na versão de 7 bits, esse custo cai para 30. Também passamos a ordenar os pixels por intensidade e testar os 15 cortes possíveis entre os dois grupos, além da opção de um único grupo. Escolhemos a divisão com menor erro quadrático e preservamos as posições originais no mapa.

Estas foram as medições com a mesma imagem `4.1.01.pgm` de 256 × 256 pixels. O tamanho inclui o cabeçalho.

| Argumentos | Versão | Bytes | bpp | PSNR |
|---|---|---:|---:|---:|
| `4 8` | AMBTC de referência | 16.387 | 2,000366 | 33,46 dB |
| `4 7` | Escolha do corte com menor erro | 15.363 | 1,875366 | 33,98 dB |
| `4 auto` | Distribuição de bits entre os blocos | 16.384 | 2,000000 | 35,67 dB |

O modo de 7 bits gerou o menor arquivo. O adaptativo aproveitou os 1.021 bytes que ainda cabiam no limite da categoria e ganhou 1,69 dB em relação a ele.

### Como o modo adaptativo distribui os bits

Em uma região de cor uniforme, basta guardar um tom de cinza. Já em uma região com muitos detalhes, um terceiro tom pode reduzir bastante o erro. O codificador compara as opções abaixo e grava um prefixo para o decodificador saber como ler cada bloco.

| Prefixo | Representação | Custo com o prefixo |
|---|---|---:|
| `0` | Dois tons de 7 bits e mapa binário | 31 bits |
| `10` | Um tom de 8 bits, sem mapa | 10 bits |
| `110` | Dois tons de 8 bits e mapa binário | 35 bits |
| `111` | Três tons de 8 bits e mapa ternário | 53 bits |

Para uma imagem com N blocos, podemos gastar até 32N bits. Se cada bloco começar com 31 bits, sobram N bits, dos quais reservamos 24 para o cabeçalho. Sempre que um único tom representa o bloco sem aumentar o erro, economizamos mais 21 bits. Quando todos os pixels são iguais, pulamos a busca pelos cortes.

Com o saldo disponível, damos prioridade às mudanças que mais reduzem o erro por bit adicional. Essa estratégia é gulosa. Ela respeita o limite de tamanho, mas não garante a melhor combinação possível para a imagem inteira.

No bloco de três tons, cada posição recebe o índice 0, 1 ou 2. Juntamos os 16 índices em um número de base 3. Como existem 3¹⁶ combinações, o mapa cabe em 26 bits. O decodificador recupera os índices de trás para frente com divisões inteiras e restos por 3.

## Organização do código

Separamos os três programas para que a reconstrução possa ser feita sem acesso à imagem original. As rotinas compartilhadas ficam na biblioteca estática `libambtc.a`, gerada pelo Makefile. Assim, o avaliador consegue conferir a reconstrução usando a mesma função do decodificador.

| Arquivos | Responsabilidade |
|---|---|
| `apps/encoder.c`, `apps/decoder.c` e `apps/avaliador.c` | Receber os argumentos e executar cada etapa. |
| `include/pgm.h` e `src/pgm.c` | Ler, alocar, salvar e liberar as imagens. |
| `include/bitstream.h` e `src/bitstream.c` | Empacotar e recuperar os bits do arquivo binário. |
| `include/btc.h`, `src/comprimir.c` e `src/btc.c` | Definir a interface, escolher a representação dos blocos e reconstruir os pixels. |
| `tests/teste.c` | Verificar os formatos PGM, a reconstrução de blocos conhecidos, os arquivos inválidos e os resultados da amostra. |

O cabeçalho do BIN guarda os expoentes do lado da imagem e do bloco, seguidos da precisão ou do código 128 para o modo adaptativo. Por exemplo, `08 02 80` em hexadecimal identifica uma imagem de 256 × 256 pixels, blocos de 4 × 4 e modo `auto`.

## Testes com outras imagens

Também comparamos os dois modos otimizados nas 39 imagens disponíveis na coleção [Miscellaneous da USC-SIPI](https://sipi.usc.edu/database/database.php?volume=misc). Para as imagens coloridas, usamos a conversão para cinza com arredondamento de `0,299R + 0,587G + 0,114B`.

| Modo | Maior bpp nas 39 imagens | PSNR médio nas mesmas 38 imagens com resultado finito |
|---|---:|---:|
| `4 7` | 1,875366 | 33,49 dB |
| `4 auto` | 2,000000 | 35,94 dB |

O modo adaptativo melhorou o PSNR nas 39 imagens. Em `ruler.512.pgm`, todos os pixels foram reconstruídos sem erro. Isso dá MSE zero e PSNR infinito. Mantivemos o resultado no CSV e retiramos essa imagem dos dois grupos apenas para calcular as médias da tabela.

Esses dados são experimentais. A conversão da USC-SIPI gerou pixels diferentes dos que estão no arquivo `4.1.01.pgm` do repositório, apesar do nome igual. Para reproduzir os testes automatizados, mantenha a amostra que acompanha o projeto.

## Declaração de uso de IA

Usamos o ChatGPT (Codex, GPT-6) principalmente para otimizar o compressor e fazer melhorias pontuais no código. Partimos da implementação da equipe e usamos a ferramenta para discutir formas de reduzir o erro, testar a distribuição de bits entre os blocos e simplificar trechos que estavam difíceis de explicar.

A ferramenta também ajudou a escrever e revisar partes do codificador e do decodificador em `src/comprimir.c` e `src/btc.c`, das rotinas de PGM e bitstream, dos cabeçalhos em `include/` e dos três programas em `apps/`. Tivemos apoio na criação dos testes, no Makefile e na revisão deste README.

Para conferir as sugestões, compilamos o projeto com GCC, rodamos os testes de `tests/teste.c` e comparamos os resultados nas 39 imagens. Por exemplo, testamos um filtro para suavizar as bordas dos blocos e decidimos deixá-lo de fora porque o PSNR médio caiu. Na revisão final, trocamos expressões ternárias por condicionais mais fáceis de acompanhar e evitamos cálculos repetidos em blocos uniformes. Conferimos que os binários, as reconstruções e o CSV continuaram idênticos aos da versão anterior.

Alguns trechos dos pedidos que fizemos à ferramenta:

- “Organize tudo para que eu clone o repositorio do projeto e o organize perfeitamente.”
- “Elimine elementos desnecessarios e otimize.”
- “Não faça grandes mudanças por favor, principalmente nos codigos que competem aos outros, apenas otimize.”
