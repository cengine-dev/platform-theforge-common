# 56 - Medir, e começar um jogo

- **Status:** in-progress, à espera do dono
- **Aberta em:** 2027-01-01
- **Entrega:** 0.56.0. Requer cengine 0.50.0
- **Na cengine:** tasks 75 e 76

- Com `CENGINE_PROFILE`, os tempos da placa vão para a tabela da `cengine`, e o quadro não espera a tela.
- `modelo/` e `tools/novo-jogo.js`: um jogo de empurrar caixas, com regras separadas da tela, testes e `compilar.bat`. A CI gera um e
  roda os testes dele. O executável só se confere na máquina de quem desenvolve.
- `AGENTS.md` e `docs/api/`.

O `.vcxproj` do `modelo/` é uma cópia do da `arena`, sem o que era dela. As partes iguais dos três poderiam virar um `.props` daqui.
