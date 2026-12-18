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

O avaliador acrescenta linhas ao CSV. Para repetir a rodada, execute em uma pasta sem resultados.csv, uma vez por imagem, mantendo os parâmetros 4 auto.

## Evolução na categoria A

| Versão | Alteração | PSNR médio em 37 imagens |
|---|---|---:|
| acba433 | AMBTC adaptativo com até três tons | 34,9054 dB |
| Recursiva | Quatro divisões sucessivas por caminho, quantização adaptativa, predição espacial e codificação aritmética | 42,8146 dB |

## Funcionamento

Em src/comprimir.c, dividir separa os valores do bloco 4×4 abaixo da média dos demais e repete o processo em cada grupo até quatro níveis. Cada grupo recebe sua média arredondada. Podem surgir até 16 grupos, inclusive grupos de um pixel. Essa extensão ultrapassa o exemplo de três tons do enunciado.

A função adaptativo busca por bisseção um passo de quantização em centésimos que caiba em 2 bits por pixel. A contagem inclui o cabeçalho e a finalização. Como os lados aceitos são múltiplos de 8, o preenchimento até o byte seguinte cabe no mesmo limite. A busca não garante ótimo global.

O fluxo contém expoentes de lado e bloco, identificador 129 e passo de 16 bits. Em src/aritmetico.h, mapa prevê cada índice pelos vizinhos já conhecidos e codifica a diferença sem perdas. Os índices representam os tons quantizados diretamente. O fluxo não guarda uma árvore nem pares de tons e mapas binários separados. Em src/btc.c o decoder refaz a previsão, soma as diferenças e recupera os tons pela escala. Também lê o formato antigo 128.

## Resultados

Nas mesmas 37 imagens oficiais, sem ruler.512.pgm e gray21.512.pgm, a média dos PSNR passou de 34,9054 dB para 42,8146 dB. O máximo foi 1,9998550415 bpp em 5.3.01.pgm. Sem substituição de infinitos. GCC 16.2.0.

## Uso de IA na versão recursiva

ChatGPT/Codex auxiliou na implementação da divisão recursiva, predição e codificação aritmética, na integração, documentação e verificação das métricas. Pedidos da equipe incluíram “Faça o melhor ganho possivel em pouco tempo” e “pode usar essa segunda”.

## Declaração de uso de IA nas etapas anteriores

Usamos o ChatGPT (Codex, GPT-6) principalmente para otimizar o compressor e fazer melhorias pontuais no código. Partimos da implementação da equipe e usamos a ferramenta para discutir formas de reduzir o erro, testar a distribuição de bits entre os blocos e simplificar trechos que estavam difíceis de explicar.

A ferramenta também ajudou a escrever e revisar partes do codificador e do decodificador em `src/comprimir.c` e `src/btc.c`, das rotinas de PGM e bitstream, dos cabeçalhos em `include/` e dos três programas em `apps/`. Tivemos apoio na criação dos testes, no Makefile e na revisão deste README.

Para conferir as sugestões, compilamos o projeto com GCC, rodamos os testes de `tests/teste.c` e comparamos os resultados nas 39 imagens. Por exemplo, testamos um filtro para suavizar as bordas dos blocos e decidimos deixá-lo de fora porque o PSNR médio caiu. Na revisão final, trocamos expressões ternárias por condicionais mais fáceis de acompanhar e evitamos cálculos repetidos em blocos uniformes. Conferimos que os binários, as reconstruções e o CSV continuaram idênticos aos da versão anterior.

Alguns trechos dos pedidos que fizemos à ferramenta:

- “Organize tudo para que eu clone o repositorio do projeto e o organize perfeitamente.”
- “Elimine elementos desnecessarios e otimize.”
- “Não faça grandes mudanças por favor, principalmente nos codigos que competem aos outros, apenas otimize.”

## Testes para a apresentação

O alvo `mingw32-make test` também gera um gradiente com barras finas em 128 × 128 e versões com ruído impulsivo em 512 × 512 e 1024 × 1024. A amostra de 256 × 256 já faz parte da suíte. Execute os testes sem definir NDEBUG e em uma pasta sem arquivos pessoais chamados teste_local.bin, teste_local.pgm ou teste_padrao.bin.

A função testar_padrao verifica o tamanho do BIN, as dimensões reconstruídas e um erro absoluto médio inferior a 20 níveis de cinza nesses padrões. Esse último limite é um critério interno para detectar falhas grosseiras. A competição usa PSNR. Os testes adicionais não entram no CSV oficial e não modificam a compressão.

## Uso de IA no histórico da equipe (inclui a versão DCT anterior)

Usamos ChatGPT/Codex e Gemini (Plus) para apoiar a implementação, revisar e otimizar o código. O ChatGPT/Codex ajudou a implementar a codificação aritmética, ajustar a quantização, adaptar os testes e conferir as medições, além de auxiliar na documentação e em partes das versões anteriores do compressor, do decoder, da biblioteca e do avaliador. O Gemini (Plus) auxiliou na transição inicial de AMBTC para DCT 8×8, na conferência dos resultados e do limite de bpp nas 37 imagens oficiais, na organização dos comandos de teste em PowerShell, na preparação de resumos da equipe e na compreensão conceitual e documentação do código.
