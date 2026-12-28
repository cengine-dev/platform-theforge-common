# 34 - O pacote de recursos

- **Status:** done (0.36.0), vista na cena 4 do `diorama` em 2026-12-28
- **Categoria:** Plataforma / 3D
- **Roteiro (cengine):** [fases](../../../cengine/.ai/roteiro-fases.md), etapa 2

## O problema

Soltar uma fase era chamar um `unload` para cada recurso, na ordem certa. Esquecer um não
dá erro: a memória só cresce a cada troca.

## O que entrou

`PacoteDeRecursos`: carrega com os mesmos nomes das funções de hoje, devolve os mesmos
handles e solta tudo com um `unload()`, ou quando deixa de existir.

## Decisões

- **Atores primeiro**, porque prendem o esqueleto e os clipes.
- **O que ficou preso continua no pacote.** Um ator criado fora pode estar usando um
  esqueleto dele. O `unload` devolve false, e o próximo tenta de novo: se o pacote o
  esquecesse, ninguém mais o soltaria.
- **Não se copia.** Dois donos soltariam a mesma coisa duas vezes.
- **Não é um gerente de recursos:** não procura por nome nem divide nada entre pacotes.
- **Sem teste automático:** ele só guarda listas e chama o `forgemesh` e o `forgeanim`,
  que precisam da placa de vídeo. A regra de quem prende quem está testada na
  `TabelaDeRecursos`.

## Como se confere

Cena 4 do `diorama`. `U` cria um boneco de fora com o esqueleto do pacote: os contadores
sobem um e param, e ele continua se mexendo. `U` de novo o destrói, e eles voltam.
