# 24 - Sombra da luz direcional

- **Status:** done (0.27.0), vista na cena 5 do `diorama` e na arena em 2026-12-28
- **Categoria:** Plataforma / 3D
- **Roteiro 3D:** etapa 5

## O que entrega

`mesh.shadowMapSize` liga (zero desliga) e `forgemesh::setShadow({ centro, raio })`
diz, a cada quadro, onde há sombra. A matriz da luz é conta pura
(`SombraDirecional.h`), coberta pela suíte do `diorama`.

## Decisões

- **O `draw` virou pedido.** A sombra precisa de todos os corpos antes de pintar o
  primeiro. A fila roda quando a primeira ponte 2D abre o overlay ou no fim do
  quadro: a cena chama as mesmas funções. Consequência: `draw` depois do primeiro
  texto é recusado, com log, e câmera e luz valem a última do quadro.
- **Um mapa só**, sem cascata: a arena cabe numa esfera.
- **O centro anda em passos de um ponto do mapa**, para a borda não cintilar quando
  a área segue alguém.

## Fora

Mais de uma luz com sombra, cascata, sombra de transparente.
