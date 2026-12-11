# Arquitetura

## Modulos

```mermaid
flowchart TD
    main --> menus
    menus --> input
    menus --> set
    menus --> relation
    menus --> venn
    menus --> import
    menus --> greek
    menus --> report
    menus --> export
    menus --> logger
    relation --> set
    relation --> expr
    input --> platform
    input --> set
    input --> greek
    import --> set
    import --> utf8
    venn --> set
    venn --> utf8
    set --> greek
    set --> utf8
    set --> common
    export --> report
    export --> utf8
    logger --> common
```

| Arquivo | Responsabilidade |
|---------|------------------|
| `common.[ch]` | Constantes, limites, `StrBuf` (texto dinamico), `str_dup` |
| `utf8.[ch]` | Decodificacao e validacao estrita, contagem de codepoints, trim |
| `platform.[ch]` | Console UTF-8, leitura de linha, criacao de diretorio, limpeza de tela (`cls`) e pausa em modo interativo |
| `logger.[ch]` | Log em arquivo com data/hora e nivel |
| `greek.[ch]` | Tabela de 24 letras gregas, conversao por nome (`alfa`/`\alpha`) e conversor de texto |
| `set.[ch]` | Conjuntos, normalizacao de elementos, parser, merge sort, buscas, operacoes |
| `venn.[ch]` | Diagrama de Venn em texto alinhado por codepoint UTF-8 |
| `import.[ch]` | Importacao de A, B e U de arquivos TXT (chave=valor) e CSV (`;` ou `,`) |
| `expr.[ch]` | Avaliador de expressoes (descida recursiva) |
| `relation.[ch]` | Relacoes, funcoes, classificacao, propriedades |
| `report.[ch]` | Relatorio acumulado da sessao |
| `export.[ch]` | TXT, CSV, XLSX, HTML, JSON, PDF |
| `input.[ch]` | Leitura validada (vazio, UTF-8, tamanho, menu numerico) |
| `menus.[ch]` | Sessao, limpeza entre telas e menus do terminal |

## Decisoes

1. **Elemento como string normalizada.** `elem_normalize` aplica conversao grega (`greek_convert_token`) e normaliza numeros em forma canonica (`%.12g`), assim `1`, `1.0` e `01` sao iguais; textos ficam como UTF-8. Igualdade e `strcmp`.
2. **Ordem total.** Numeros por valor, depois textos por bytes UTF-8 (equivale a ordem de codepoints).
3. **Merge sort recursivo** sobre `char **` com vetor auxiliar unico; estavel (`<=` na intercalacao).
4. **Operacoes** ordenam clones e usam busca binaria: O((n+m) log(n+m)).
5. **Resultados ordenados** em ordem crescente; conjuntos armazenados mantem a ordem do usuario ate serem ordenados explicitamente.
6. **Caracteres reservados** `( ) { }` sao proibidos em elementos para manter o parser de pares sem ambiguidade.
7. **Entrada e tela no Windows.** `ReadConsoleW` quando interativo, `fgets` quando redirecionada. `platform_clear` (sequencia ANSI com `ENABLE_VIRTUAL_TERMINAL_PROCESSING`) e `platform_pause` so atuam quando `stdin`/`stdout` sao terminais interativos (`isatty`), preservando testes automatizados.
8. **XLSX em C puro.** Empacotado manualmente como ZIP sem compressao (metodo Store + CRC-32) com `inlineStr` em XML UTF-8 e duas planilhas (`Relatorio` e `Contexto`).
9. **PDF** escrito manualmente (objetos, `xref`, `trailer`). Letras gregas mapeadas para a fonte Symbol; Latin-1 em Courier com WinAnsiEncoding.
10. **CSV** com BOM e `;` para abrir corretamente no Excel pt-BR.

## Fluxo de dados

```mermaid
flowchart LR
    U[Usuario / Arquivo] --> I[input / import: valida e converte grego]
    I --> S[set / relation / venn]
    S --> R[report]
    R --> E[export]
    E --> F[exports/*.txt csv xlsx html json pdf]
    S --> L[logger]
    I --> L
```
