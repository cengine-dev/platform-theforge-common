# 28 - Rastro, e achar a mão

- **Status:** done (0.30.0, experimental), vista na cena 8 do `diorama` em 2026-12-28
- **Categoria:** Plataforma / 3D
- **Roteiro dos projéteis:** etapa 3

## O que entrega

- **`Particulas::soltar`**, com `Rastro` e `FioDeRastro`: partículas deixadas aos
  poucos por algo que anda. Conta pura, com testes.
- **`forgeanim::findJoint(rig, "mao")`**: a junta pelo nome do osso no Blender.
- **`paraColunaMaior`**: a matriz do The-Forge na forma da engine, para a junta ser
  pai no `attach`.

## Decisões

- **As partículas se espalham pelo caminho do quadro**, cada uma com a idade que
  teria. Soltando todas na posição final, um tiro rápido deixaria punhados, e o
  rastro mudaria com a taxa de quadros.
- **O fio é de quem solta, e não das partículas.** Vários tiros dividem o mesmo
  `Particulas`, e um tiro que morre não apaga o rastro dele.
- **Nada de "evento de animação".** O instante de soltar é regra do jogo, contada
  por ele com o mesmo `dt` do ator. Clipe e regra andam juntos porque começam juntos.
- **A pose anda antes de se perguntar onde está a mão.** Ao contrário, o tiro nasce
  onde ela estava no quadro anterior.

## O que ficou com o jogo

Encostado numa parede fina, a mão já está do outro lado, e o tiro nasceria lá. O
caminho tem de começar no peito: `SaidaDoTiro.h`, no `diorama`, faz isso com a
`sweep`. A arena vai precisar do mesmo.
