# 32 - A malha por dentro

- **Status:** done (0.34.0), vista no `diorama` e na arena em 2026-12-28
- **Categoria:** Plataforma
- **Plano de saúde (cengine):** etapa 5 (itens S5, S6 e O1)

## O que entrou

- **O1:** o `ForgeMesh.h`, de 1575 linhas, virou seis cabeçalhos por assunto. Primeiro
  só mover, num commit; depois quebrar o `load` de 260 linhas em funções, em outro.
- **S5:** o que vem depois da pose mora em `mesh_vertice.h.fsl` (a malha) e
  `mesh_sombra_vertice.h.fsl` (a sombra). São dois arquivos porque a saída do vértice é
  outra em cada passe.
- **S6:** o `forgeskeleton` mostra o esqueleto que o `forgeanim` já carregou.
- **De passagem:** `enterOverlay` e `returnToScene` ligam o alvo pela mesma função; os
  atores usam a `TabelaDeRecursos`; `forgemesh::loadColor`.

## Como foi conferido

- Mover: cada linha do arquivo antigo está em um dos novos, uma vez só, e essa versão
  compilou sozinha.
- Shaders, antes e depois, desmontados: em três, dos quais dois mudaram a ordem das
  instruções, cada saída e cada desvio calcula a mesma expressão. O quarto é o mesmo
  binário.
- `projeto-antigo.ps1` passa.

## O que ainda se parece

O detector ainda aponta listas de campos do The-Forge (layout de vértice, mistura) em
`ForgeLineUi`, `ForgeSpriteUi`, `ForgeBillboard` e na malha. São declarações com
valores próprios de cada um, e não uma conta repetida.
