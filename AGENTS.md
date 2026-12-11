# AGENTS.md

Convencoes para agentes de IA e colaboradores deste repositorio.

## Contexto

Calculadora de conjuntos em C. Leia `README.md` e `docs/ARQUITETURA.md` antes de alterar codigo.

## Comandos

```powershell
.\build.ps1 build   # compila
.\build.ps1 test    # testes; deve terminar com 0 falhas
```

## Regras

- C11/GNU, sem dependencias externas. Compilar com `-Wall -Wextra` sem avisos.
- Sem emojis em codigo, mensagens, documentos e relatorios gerados.
- Texto de interface em portugues. Fontes em UTF-8.
- Toda entrada do usuario passa por `input.c` ou pelos parsers (`set_parse`, `rel_parse`); nunca usar `scanf`.
- Todo novo comportamento exige teste em `tests/test_main.c`.
- Limites de `common.h` nao devem ser removidos; ajuste-os com justificativa.
- Ordenacao de conjuntos usa `set_sort` (merge sort recursivo); nao substituir por `qsort`.
- Resultados mostrados ao usuario devem ser registrados com `emit()` (relatorio + log).
- Nao versionar `calculadora.exe`, `logs/`, `exports/`, `*.o`.

## Papeis

| Papel | Responsabilidade | Entregavel |
|-------|------------------|------------|
| Arquiteto | Modulos, limites, decisoes | `docs/ARQUITETURA.md` |
| Implementador | Codigo em `src/` | Build sem avisos |
| QA | Testes e casos de borda de entrada | `tests/`, resultados em `TODO.md` |
| Documentador | README, manual, plano | `README.md`, `docs/` |
| Revisor | Revisao de seguranca de memoria e UTF-8 | Comentarios de revisao |

## Checklist antes de concluir uma tarefa

1. Compila sem avisos.
2. Testes passam.
3. Entradas vazias e invalidas tratadas com mensagem.
4. Documentacao atualizada (README, TODO).
