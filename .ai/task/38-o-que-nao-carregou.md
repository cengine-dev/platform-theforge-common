# 38 - O que não carregou

- **Status:** done (0.40.0), conferida na arena em 2026-12-29
- **Categoria:** Plataforma / 3D
- **Origem:** etapa 5 do [roteiro do cenário](../../../cengine/.ai/roteiro-cenario.md)

Um recurso que falta não para o jogo: sem material o corpo sai branco, sem malha ele some.
O log diz qual e por quê, mas quem joga não lê o log. Foi assim que os arqueiros da cripta
ficaram brancos e pareceram de propósito.

`forgemesh::Stats::falhas` e `forgeanim::Stats::falhas` contam os pedidos que falharam desde
que o casco abriu. O casco **não desenha** o aviso: só quem faz o jogo sabe onde ele cabe. A
arena o escreve no canto de baixo.

Também sai o EXPERIMENTAL da `CenaDeArquivo` (task 37).
