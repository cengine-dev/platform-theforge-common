# 52 - Uma perna que alcança

- **Status:** done, visto em 2026-12-31 na cena 22 do `diorama`
- **Categoria:** Plataforma / animação
- **Roteiro dos pés na ladeira (cengine):** etapa 2
- **Precisa da cengine 0.44.0**

A conta é da `cengine` (`math3d/Limb.hpp`). Aqui, o `bendLimb` lê as três juntas depois da animação e aplica os giros nelas e no
que sai delas. A ponta guarda a inclinação que a animação lhe deu: o pé não aponta para onde a canela foi.

A torção do tronco e o `rotateJoint` levam o galho com a mesma função. Mexer na coxa não toca no tronco, e por isso a perna
convive com o golpe em camada e com o tronco virado.

**Por que não o `TwoBonesIK` da The-Forge:** ele mexe na pose local e refaz o esqueleto inteiro a cada perna, o que apagaria a
torção do tronco. As duas contas concordam: em 20 mil pernas sorteadas, o pé no mesmo ponto, e o joelho a menos de 0,2 mm.
