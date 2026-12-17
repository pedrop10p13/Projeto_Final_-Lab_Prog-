# Compressão de imagens PGM com DCT 8×8

Trabalho final de Laboratório de Programação do IFCE, campus Maracanaú, semestre 2026.2.

**Equipe:** Cláudio Igor Garcês Cariolano, Pedro Vinicius da Silva Gonçalves, Davi Guilherme Alencar e Miguel Silveira Sales.

Participamos da categoria A. O limite de 2 bits por pixel vale para cada arquivo completo, incluindo o cabeçalho e o preenchimento do último byte.

## Como executar

Na raiz do projeto, com GCC e MinGW no Windows, rode os comandos abaixo. O avaliador acrescenta uma linha ao resultados.csv da pasta atual. Para preservar a rodada da competição, execute a demonstração em outra pasta.

```powershell
mingw32-make -B
mingw32-make test
New-Item -ItemType Directory -Force demonstracao
Push-Location demonstracao
..\encoder.exe ..\4.1.01.pgm saida.bin
..\decoder.exe saida.bin reconstruida.pgm
..\avaliador.exe ..\4.1.01.pgm reconstruida.pgm saida.bin
Pop-Location
```

No Linux, use make e make test. Os executáveis ficam na raiz e dispensam a extensão .exe. A entrada pode ser PGM P2 ou P5 quadrado de lado 128, 256, 512 ou 1024 com máximo de 1 a 255. Os argumentos opcionais antigos de bloco e precisão continuam aceitos por compatibilidade e não alteram a DCT.

## Como comprimimos a imagem

Dividimos a imagem em blocos de 8 × 8, subtraímos 128 de cada pixel e aplicamos a transformada discreta de cosseno. O primeiro coeficiente (DC) representa o nível médio do bloco em outra escala. Guardamos a diferença entre ele e o DC anterior, ambos quantizados. Os outros 63 coeficientes (AC) representam variações espaciais e são percorridos em zigue-zague.

Para um passo Q, arredondamos cada coeficiente dividido por Q. Nos AC, valores com módulo inferior a 0,72 Q viram zero. Assim, podemos gastar menos bits em pequenas oscilações e usar um passo mais fino em outras partes da imagem. A busca binária testa valores de Q em centésimos e conta o fluxo antes de gravar. Guardamos um valor que caiba no limite. A busca não garante o melhor PSNR possível.

A codificação aritmética em src/aritmetico.h reduz um intervalo de 32 bits conforme cada decisão binária. Para representar a magnitude, indicamos quantos bits ela precisa. As probabilidades dessa etapa são atualizadas de acordo com a posição na varredura, a quantidade de coeficientes ativos até ali e o bit da categoria. Sinal e bits restantes usam probabilidades iguais. O decoder repete as mesmas atualizações, sem consultar a imagem original.

O cabeçalho contém o expoente do lado, o expoente do bloco (3), o identificador do formato e o passo Q multiplicado por 100. Os três primeiros campos ocupam um byte cada e o último ocupa dois. O encoder grava o formato 100. O decoder lê também o formato 99, com prefixos e fim de bloco, do commit a551fba. Para recuperar os pixels, desfazemos a predição, multiplicamos por Q, aplicamos a DCT inversa, somamos 128 e limitamos o resultado a 0–255.

## Resultados da categoria A

A rodada usou as 37 imagens de imagens_pgm.zip. Por orientação do professor, ruler.512.pgm e gray21.512.pgm ficam fora da avaliação. Calculamos a média aritmética dos 37 valores em dB sem converter PSNR infinito.

| Versão | PSNR médio | Maior bpp | Imagem no máximo |
|---|---:|---:|---|
| DCT com prefixos (a551fba) | 39,64 dB | 1,9998779297 | 5.1.10.pgm |
| DCT com codificação aritmética | 43,07 dB | 2,0000000000 | 4.2.03.pgm |

O resultados.csv contém somente a segunda rodada. A qualidade aumentou nas 37 imagens. Para reproduzir a medição, use uma pasta vazia e execute os três programas uma vez para cada original, mantendo o mesmo binário para o decoder e o avaliador.

## Testes para a apresentação

O alvo `mingw32-make test` também gera um gradiente com barras finas em 128 × 128 e versões com ruído impulsivo em 512 × 512 e 1024 × 1024. A amostra de 256 × 256 já faz parte da suíte. Execute os testes sem definir NDEBUG e em uma pasta sem arquivos pessoais chamados teste_local.bin, teste_local.pgm ou teste_padrao.bin.

A função testar_padrao verifica o tamanho do BIN, as dimensões reconstruídas e um erro absoluto médio inferior a 20 níveis de cinza nesses padrões. Esse último limite é um critério interno para detectar falhas grosseiras. A competição usa PSNR. Os testes adicionais não entram no CSV oficial e não modificam a compressão.

## Uso de IA

Usamos ChatGPT/Codex e Gemini (Plus) para apoiar a implementação, revisar e otimizar o código. O ChatGPT/Codex ajudou a implementar a codificação aritmética, ajustar a quantização, adaptar os testes e conferir as medições, além de auxiliar na documentação e em partes das versões anteriores do compressor, do decoder, da biblioteca e do avaliador. O Gemini (Plus) auxiliou na transição inicial de AMBTC para DCT 8×8, na conferência dos resultados e do limite de bpp nas 37 imagens oficiais, na organização dos comandos de teste em PowerShell, na preparação de resumos da equipe e na compreensão conceitual e documentação do código.
