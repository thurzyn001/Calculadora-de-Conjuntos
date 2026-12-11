# TODO

## Concluido

- [x] Base: StrBuf, UTF-8 estrito, plataforma, logger
- [x] Conjuntos, parser, normalizacao numerica, merge sort recursivo, busca linear e binaria
- [x] Uniao, interseccao, diferenca, diferenca simetrica, complementar, inclusao, cardinalidade
- [x] Produto cartesiano e conjunto das partes
- [x] Relacoes: dominio, imagem, inversa, propriedades, equivalencia, ordem parcial
- [x] Funcoes injetora, sobrejetora, bijetora (pares e expressao f(x))
- [x] Validacao de entradas vazias e invalidas
- [x] Exportacao TXT, CSV, XLSX (Excel nativo), HTML, JSON, PDF
- [x] Diagrama de Venn em ASCII para A, B e U e entrada guiada por regioes
- [x] Importacao de conjuntos a partir de arquivo TXT/CSV
- [x] Digitacao de letras gregas por nome (`alfa`, `pi`, `\alpha`), tabela e conversor no menu
- [x] Limpeza de tela (`cls`) e pausa entre menus, opcoes e entradas
- [x] Menus, ajuda, visualizacao do log
- [x] Testes unitarios, README, plano, arquitetura, AGENTS
- [x] Empacotamento limpo para envio por e-mail (`.\build.ps1 zip` / `make zip`)

## Backlog

- [ ] Composicao de funcoes e funcao inversa como objeto reutilizavel
- [ ] Mais de dois conjuntos nomeados (C, D, ...)
- [ ] Fecho reflexivo, simetrico e transitivo de relacoes
- [ ] Fonte TrueType embutida no PDF para Unicode completo
- [ ] Testes automatizados de interface (entrada redirecionada)
- [ ] Rotacao do arquivo de log

## Limitacoes conhecidas

- Elementos nao podem conter `( ) { }` nem espacos (separe por virgula).
- PDF: apenas Latin-1 e letras gregas; outros caracteres viram `?`.
- Propriedades de relacao limitadas a 400 pares.
- Conjuntos limitados a 2000 elementos; P(A) listado ate |A| = 10.
