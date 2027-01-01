# 54 - Revisão do ciclo dos pés na ladeira

- **Status:** done, aprovada em 2027-01-01
- **Categoria:** Plataforma
- **Entrega:** 0.54.1, com a cengine 0.47.0

O `bendLimb`, o `rotateJoint` e o `plantFeet` deixam de ser experimentais, porque a `arena` os usa. Só o `setTone` ainda é. O giro
ao contrário vem da `math3d`. A ficha é a dos [pés no chão](../../../cengine/docs/pes-no-chao.md), na `cengine`, e o balanço do ciclo
está na task 70 de lá.
