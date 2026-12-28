# 33 - Soltar esqueleto e animação

- **Status:** done (0.35.0), vista na cena 4 do `diorama` em 2026-12-28
- **Categoria:** Plataforma / 3D
- **Roteiro (cengine):** [fases](../../../cengine/.ai/roteiro-fases.md), etapa 1

## O problema

Cabiam 8 esqueletos e 64 clipes até o programa fechar. Um jogo com um inimigo diferente
por fase enche a lista, e o `diorama` já gastava 5 dos 8.

## O que entrou

- `unloadRig` e `unloadClip`, com os handles da `TabelaDeRecursos`: o antigo não passa
  a apontar para quem ocupou o lugar.
- **O que está em uso não sai.** A tabela conta quem depende de cada recurso
  (`prender` e `largar`): os atores, e o `forgeskeleton`, que guarda um ponteiro para o
  esqueleto que mostra.
- `forgeanim::stats()`.

## Decisões

- **Recusar, e não destruir os atores junto.** Destruir esconderia o erro de quem chamou:
  o personagem sumiria sem explicação.
- **Sem espera da GPU.** Nada da animação está lá, e a vaga volta na hora.
- **A vaga volta com um objeto novo.** O `Exit` do The-Forge deixa a contagem de juntas e
  a duração antigas, e um arquivo que falta pareceria carregado na vaga reaproveitada.

## Como se confere

Cena 4 do `diorama`: o boneco é solto e recarregado quatro vezes por segundo, com
esqueleto e clipe, e a dobra continua de onde estava. `U` tenta soltar o esqueleto em uso.
