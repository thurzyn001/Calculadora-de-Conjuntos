# Plano de Implementacao

## 1. Objetivo

Calculadora de conjuntos A, B e universo U em C, com operacoes de conjuntos, relacoes, funcoes
(injetora, sobrejetora, bijetora), UTF-8 com letras gregas, validacao, log, ordenacao por merge
sort recursivo, busca e exportacao (CSV, HTML/Excel, PDF, JSON, TXT).

## 2. Decisoes confirmadas com o usuario

| Tema | Decisao |
|------|---------|
| Plataforma | Windows com MinGW/GCC, portavel para Linux |
| Elementos | Numeros (inteiros/reais) e texto UTF-8, incluindo letras gregas |
| Exportacao | CSV, HTML (Excel), PDF em C puro, TXT, JSON |
| Funcoes | Por pares (x,y) e por expressao f(x) |
| Dependencias | Nenhuma; Makefile e testes proprios |

## 3. Requisitos

### Funcionais

| ID | Requisito | Modulo |
|----|-----------|--------|
| RF01 | Definir A, B e U (digitacao, regioes de Venn ou importacao TXT/CSV) | menus, set, import |
| RF02 | Uniao, interseccao, diferenca, diferenca simetrica | set |
| RF03 | Complementar em relacao a U | set |
| RF04 | Inclusao, igualdade, disjuncao, cardinalidade | set |
| RF05 | Produto cartesiano, conjunto das partes e diagrama de Venn | menus, venn |
| RF06 | Relacoes: dominio, imagem, inversa, propriedades, equivalencia, ordem | relation |
| RF07 | Funcoes injetora, sobrejetora, bijetora, com justificativa | relation |
| RF08 | Funcao por expressao f(x) | expr, relation |
| RF09 | Merge sort recursivo (asc/desc) | set |
| RF10 | Busca linear e binaria | set |
| RF11 | Exportar TXT, CSV, XLSX, HTML, JSON, PDF | export |
| RF12 | Registro de eventos em arquivo | logger |
| RF13 | Menus organizados com `cls` e suporte a letras gregas por nome | menus, greek, platform |

### Nao funcionais

- RNF01: UTF-8 estrito (rejeita overlong, substitutos, truncados); console Windows em UTF-8 via `ReadConsoleW`.
- RNF02: Sem dependencias externas; compila com `-Wall -Wextra` sem avisos.
- RNF03: Limites explicitos (2000 elementos por conjunto, 5000 pares) contra consumo excessivo.
- RNF04: Sem emojis em codigo, interface e documentos.
- RNF05: Nenhuma entrada do usuario causa falha: toda leitura e validada com mensagem clara.

## 4. Fases

| Fase | Entregas | Status |
|------|----------|--------|
| 0 | Levantamento e decisoes | concluida |
| 1 | Base: StrBuf, UTF-8, plataforma, log | concluida |
| 2 | Nucleo: conjuntos, parser, merge sort, busca | concluida |
| 3 | Relacoes, funcoes e avaliador de expressoes | concluida |
| 4 | Relatorio e exportadores | concluida |
| 5 | Menus e validacao de entrada | concluida |
| 6 | Testes e documentacao | concluida |
| 7 | Evolucoes (ver TODO.md) | aberta |

## 5. Estrategia de testes

- Unitarios (`tests/test_main.c`): UTF-8, parser de conjuntos (casos validos e invalidos), ordenacao e
  busca (incluindo 1500 elementos pseudo-aleatorios), operacoes, expressoes, classificacao de funcoes,
  propriedades de relacoes, geracao dos cinco formatos.
- Manual: percorrer menus com entradas vazias, malformadas e com letras gregas.
- Criterio de aceite: `make test` ou `.\build.ps1 test` sem falhas.

## 6. Riscos

| Risco | Mitigacao |
|-------|-----------|
| Console Windows corromper UTF-8 | `ReadConsoleW` + `WideCharToMultiByte`, code page 65001 |
| PDF sem fonte Unicode | Fontes padrao Courier e Symbol; demais caracteres viram `?` (documentado) |
| Custo cubico de transitividade | Limite de 400 pares |
| Excel interpretar texto como formula | Prefixo `'` em celulas CSV iniciadas por `= + - @` |
