# 30 - Um lote só para as pontes 2D

- **Status:** done (0.32.0), vista na cena 10 do `diorama` e na arena em 2026-12-28
- **Categoria:** Plataforma
- **Plano de saúde (cengine):** etapa 3 (itens S1, D1 e HUD)

## O problema

`ForgeLineUi.cpp` e `ForgeSpriteUi.cpp` eram quase o mesmo arquivo, e quatro consertos
foram feitos uma vez em cada um. E um atlas ausente derrubava o jogo.

## O que entrou

- `LoteDoQuadro.h`: só a conta (trecho, teto, descarte). Tem testes no CI.
- `ForgeLote.h`: buffer, avisos, desenho e pipeline de tela. As pontes ficam com o
  vértice, o shader e os contadores delas.
- `forgeline::drawRect`.
- O atlas é conferido antes de carregar, e a carga é esperada antes de ler o tamanho.

## Decisões

- **Cabeçalho, e não `.cpp`:** os projetos antigos listam os `.cpp` à mão.
- **O `ForgeBillboard.h` ficou de fora.** Ele guarda pedidos, ordena por profundidade e
  desenha dentro da cena; o lote desenha na ordem pedida e por cima. O motivo está
  anotado nele.
- **`drawRect` entra inteiro ou não entra.** Meio retângulo seria um triângulo solto.

## Limite que continua

Entre dois textos, os sprites saem sempre antes das linhas, seja qual for a ordem das
chamadas. Um sprite sobre uma barra precisa de um `drawText` entre os dois. Já era
assim; mudar isso alteraria o desenho dos projetos antigos.
