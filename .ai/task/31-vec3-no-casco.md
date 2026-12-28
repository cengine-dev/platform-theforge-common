# 31 - O `Vec3` no casco

- **Status:** done (0.33.0), vista no `diorama` e na arena em 2026-12-28
- **Categoria:** Plataforma
- **Plano de saúde (cengine):** etapa 4 (item S2)

## O problema

O casco guardava posição em `float[3]` e refazia à mão produto, comprimento e
normalização. Do outro lado, a arena e o `diorama` tinham cada um a sua função
`copiar`, só para passar um `Vec3` adiante.

## O que entrou

1. **`TheForgeCommon3D`**, no molde do `TheForgeCommonSkeleton`. Sem ela, o
   `TheForgeWindowManager.cpp` não inclui o `ForgeMesh.h`. É o que deixa os projetos
   antigos compilando sem a `math3d`.
2. **`ForgeMeshCena.h`**: as luzes e o `Billboard`, que têm `Vec3`. O
   `ForgeMeshDesc.h`, que todos incluem, continua sem depender da engine.
3. A troca em luz, sombra, billboard, partículas e na ordem dos transparentes.

## Como foi conferido

- Os testes mudaram só na forma dos argumentos; os valores esperados são os mesmos.
- Sombra e partículas, antes e depois, com entradas sorteadas: 66.480 números, todos
  idênticos.
- `projeto-antigo.ps1` passa. Sem a propriedade, a arena para no erro que diz o nome
  dela.

## O que fica como estava

Cor é `float[3]`: não é posição nem direção. O `vec3` do The-Forge continua por
dentro, onde se fala com a placa.
