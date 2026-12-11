# Calculadora de Conjuntos

Calculadora de conjuntos em C (C11/GNU, zero dependencias externas) com menus de terminal
organizados (limpeza de tela a cada menu/entrada), suporte a UTF-8 e digitacao facil de letras
gregas, diagrama de Venn, importacao de arquivo, validacao de entrada, registro em arquivo (log)
e exportacao de relatorios (inclusive `.xlsx` nativo).

## Funcionalidades

| Area | Recursos |
|------|----------|
| Conjuntos | Definicao de A, B e universo U: digitacao direta, por regioes de Venn, ou importacao TXT/CSV |
| Letras gregas | Conversao automatica por nome (`alfa`, `beta`, `gama`, `pi`, `\alpha`, `\Alfa`), tabela e conversor no menu |
| Operacoes | Uniao, interseccao, diferenca (A-B, B-A), diferenca simetrica, complementar (em U), inclusao, igualdade, disjuncao, cardinalidades, produto cartesiano A x B, conjunto das partes P(A), diagrama de Venn |
| Relacoes | Relacao R em A x B por pares; dominio, imagem, inversa; reflexiva, irreflexiva, simetrica, antissimetrica, transitiva, equivalencia (com classes), ordem parcial |
| Funcoes | Definicao por pares ou por expressao f(x); verificacao de funcao; injetora, sobrejetora, bijetora com contra-exemplos |
| Ordenacao | Merge sort recursivo (estavel), crescente e decrescente |
| Busca | Linear e binaria, com contagem de comparacoes |
| Validacao | Entrada vazia, UTF-8 invalido, caracteres de controle, virgulas sobrando, chaves sem par, elementos longos, opcoes invalidas, pares malformados |
| Registro | `logs/calculadora.log` (data, nivel, evento) e visualizacao no menu |
| Exportacao | TXT, CSV (Excel), XLSX (Excel nativo), HTML (navegador/Excel), JSON, PDF (todos em C puro) |

## Compilar e executar

Requisitos: GCC (MinGW-w64/MSYS2 no Windows) ou outro compilador C11.

Windows (PowerShell, sem make):

```powershell
.\build.ps1 build     # gera calculadora.exe
.\build.ps1 test      # compila e executa os testes
.\build.ps1 run
.\build.ps1 zip       # gera Calculadora-de-Conjuntos-envio.zip (sem .exe/.ps1/.git)
```

Se o PowerShell bloquear a execucao de scripts (`ExecutionPolicy`), ou se voce estiver no **Prompt de Comando (CMD)** (onde `.\build.ps1` abre o arquivo no Bloco de Notas em vez de executar), rode explicitamente via `powershell`:

```cmd
powershell -ExecutionPolicy Bypass -File .\build.ps1 build
powershell -ExecutionPolicy Bypass -File .\build.ps1 zip
```

Ou compile diretamente com o `gcc`:

```powershell
gcc -std=gnu11 -Wall -Wextra -O2 src/common.c src/utf8.c src/platform.c src/logger.c src/greek.c src/set.c src/venn.c src/import.c src/expr.c src/relation.c src/report.c src/export.c src/input.c src/menus.c src/main.c -o calculadora.exe -lm
```

Linux, macOS ou Windows com make:

```sh
make          # gera ./calculadora
make test     # executa os testes unitarios
make run
make zip      # gera pacote limpo para envio por e-mail
```

## Como usar com elementos comuns e letras gregas

Exemplo: universo `U = A uniao B`, `A = {1, 2, 3, 4, π}` e `B = {α, β, γ, 1, 4, π}` (com `1, 4, π` em comum, ou `4, π` em comum):

### Modo 1: Digitar A e B normalmente (recomendado)

```
Menu principal -> 1 (Definir conjuntos) -> 1 (Digitar A e B)
  Conjunto A: 1, 2, 3, 4, pi
  Conjunto B: alfa, beta, gama, 1, 4, pi
  Universo U: [ENTER]          <- deixa vazio para usar U = A uniao B
```

O programa converte `pi -> π`, `alfa -> α`, `beta -> β`, `gama -> γ`, detecta os elementos comuns
(`{1, 4, π}`), exibe o diagrama de Venn com cada regiao separada e usa `A uniao B` como universo.

### Modo 2: Montar pelas regioes do diagrama de Venn

```
Menu principal -> 1 (Definir conjuntos) -> 2 (Montar pelas regioes)
  Somente em A: 2, 3
  Comuns a A e B: 1, 4, pi
  Somente em B: alfa, beta, gama
  Fora de A e B: [ENTER]
```

Cada elemento e informado em uma unica regiao, sem risco de duplicacao, e o programa monta `A`, `B` e `U` automaticamente.

### Modo 3: Importar de arquivo TXT ou CSV

```
Menu principal -> 1 (Definir conjuntos) -> 3 (Importar de arquivo TXT/CSV)
```

Formatos aceitos (UTF-8; nomes gregos tambem sao convertidos):

- Chave e valor (`.txt`):
  ```
  A = {1, 2, 3, 4, pi}
  B = alfa, beta, gama, 4, pi
  # U e opcional; se omitido, usa A uniao B
  ```
- Colunas CSV (`.csv`, separador `;` ou `,`):
  ```
  A;B;U
  1;4;1
  2;pi;2
  ```

## Letras gregas sem copiar simbolos

- Digite o nome em portugues ou ingles: `alfa`/`alpha`, `beta`, `gama`/`gamma`, `delta`, `pi`, `omega` etc.
- Primeira letra maiuscula gera maiuscula (`Alfa` -> `Α`, `Delta` -> `Δ`, `Omega` -> `Ω`).
- Com barra invertida funciona sempre, mesmo dentro de expressoes ou texto misto (`\alfa`, `\pi`, `\Omega1`).
- No menu principal, a opcao **6 (Letras gregas)** mostra a tabela completa, oferece um conversor interativo e permite ativar ou desativar a conversao automatica sem barra.

## Formatos de entrada

- Conjuntos: `{1, 2, 3}`, `1 2 3`, `{alfa, beta, pi}`, `{}` (vazio). Decimais com ponto (`1.5`);
  `1.0` e `1` sao o mesmo elemento.
- Pares: `(1,a) (2,b)` ou `{(1,alfa), (2,beta)}`.
- Funcoes: `2*x + 1`, `x^2`, `sqrt(x)`, `sin(pi*x)`. Funcoes: `sqrt abs sin cos tan ln log exp floor ceil`.
  Constantes: `pi`, `e`. Nao ha multiplicacao implicita (use `2*x`). Pontos onde f e indefinida
  (ex.: `1/x` em 0) sao omitidos e a funcao fica incompleta, o que e informado na classificacao.

Ordem dos elementos: numeros (por valor) antes de textos (por codepoint Unicode).

## Exportacao

Cada resultado exibido e acumulado no relatorio da sessao. O menu 5 grava em `exports/` com o
nome `relatorio_AAAAMMDD_HHMMSS.<ext>`:

- **TXT**: texto formatado.
- **CSV**: UTF-8 com BOM, separador `;` (abre direto no Excel pt-BR), celulas protegidas contra injecao de formula.
- **XLSX**: arquivo Excel nativo (Office Open XML em C puro), com duas planilhas (`Relatorio` e `Contexto`), cabecalho formatado e quebra de linha.
- **HTML**: tabela estilizada; abre no navegador e no Excel.
- **JSON**: estrutura com contexto e registros.
- **PDF**: Courier para texto Latin-1 e fonte Symbol para letras gregas; paginacao automatica.
  Caracteres fora de Latin-1 e do alfabeto grego aparecem como `?` no PDF (limitacao das fontes padrao).

## Estrutura do projeto

```
src/        codigo-fonte (ver docs/ARQUITETURA.md)
tests/      testes unitarios (tests/test_main.c)
docs/       plano de implementacao, arquitetura, decisoes
AGENTS.md   papeis e convencoes para agentes de IA / colaboradores
TODO.md     backlog e status
Makefile, build.ps1
```

## Documentacao

- [Plano de implementacao](docs/PLANO_IMPLEMENTACAO.md)
- [Arquitetura e decisoes](docs/ARQUITETURA.md)
- [Convencoes para agentes](AGENTS.md)
- [Backlog](TODO.md)

## Licenca

Ver [LICENSE](LICENSE).
