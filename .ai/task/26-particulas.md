# 26 - Partículas

- **Status:** done (0.27.0), vista na cena 5 do `diorama` e na arena em 2026-12-28
- **Categoria:** Plataforma / 3D
- **Roteiro 3D:** etapa 5

Duas peças: `Particulas.h` move (conta pura, com testes) e
`forgemesh::drawBillboard` desenha um círculo macio virado para a câmera. `glow` 1
soma luz, 0 cobre o fundo; é a mesma mistura, sem trocar de pipeline.

Liga com `mesh.maxBillboards`. O que não couber conta em `Stats::dropped`.

**Fora:** textura, partícula que colide, simulação na GPU.
