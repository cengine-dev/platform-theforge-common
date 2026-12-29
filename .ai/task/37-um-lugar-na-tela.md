# 37 - Um lugar na tela

- **Status:** done (0.39.0), visto no `diorama` e na arena em 2026-12-29
- **Categoria:** Plataforma / 3D
- **Origem:** etapa 3 do [roteiro do cenário](../../../cengine/.ai/roteiro-cenario.md)

A `cengine::scene3d` diz o que há num arquivo de cena. Isto o põe na tela. Nasceu na cena 13
do `diorama`; quando a arena precisou do mesmo, subiu para cá em vez de ser copiado.

- **`lerCena(nome)`** lê de `assets/scenes/`, pelo sistema de arquivos do The-Forge.
- **`CenaDeArquivo`** carrega cada malha e material uma vez, num `PacoteDeRecursos`, e
  desenha os objetos.
- **Só os objetos.** Luz, caixa e ponto são do jogo: a tocha da arena tremula, e a do
  `diorama` não.
- **A pasta sai da das malhas.** Usar o `RD_OTHER_FILES` tirou do The-Forge o `gpu.data`, e
  o `diorama` deixou de abrir.
