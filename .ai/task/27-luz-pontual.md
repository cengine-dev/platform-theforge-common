# 27 - Luz pontual

- **Status:** done (0.29.0), vista na cena 7 do `diorama` e usada na arena em 2026-12-28
- **Categoria:** Plataforma / 3D
- **Roteiro dos projéteis:** etapa 2

## O que entrega

`forgemesh::addPointLight({ posição, cor, intensidade, alcance })`, a cada quadro.
Ilumina malha comum e animada, com o normal map.

## Decisões

- **Pedida por quadro, como o `draw`.** Um tiro nasce e morre o tempo todo; um
  handle de luz para criar e liberar seria mais uma coisa a esquecer.
- **No máximo 8 por quadro.** Cada ponto da tela soma todas elas. Passando disso
  ficam as que mais aparecem na tela, e não as primeiras pedidas; `Stats::luzesDeFora`
  conta o resto. Quem escolhe é conta pura (`LuzesPontuais.h`).
- **Chega a zero no alcance**, em vez de ser cortada: sem isso haveria um círculo de
  borda dura no chão.
- **O alcance pesa na escolha.** Uma luz fraca de alcance enorme toma o lugar de uma
  útil, e por isso o cabeçalho pede alcance pequeno.

## Limites conhecidos

- **Atravessa parede:** não há sombra de luz pontual. Fora do roteiro.
- Passando de 8, a que sai e a que entra trocam de uma vez, e isso pode piscar.
- As partículas não são iluminadas por ela.
