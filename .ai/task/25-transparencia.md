# 25 - Transparência

- **Status:** done (0.27.0), vista na cena 5 do `diorama` e na arena em 2026-12-28
- **Categoria:** Plataforma / 3D
- **Roteiro 3D:** etapa 5

`MaterialDesc::opacity` abaixo de 1. Os transparentes saem depois dos opacos, do
mais longe para o mais perto, sem escrever profundidade e sem fazer sombra. A cena
pede na ordem que quiser.

**Limite conhecido:** a ordem é por objeto, pela origem dele. Dois transparentes que
se atravessam saem errados numa parte.
