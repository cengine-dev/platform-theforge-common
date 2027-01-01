# 55 - O desenho mais leve

- **Status:** in-progress (falta o dono ver na tela e aprovar)
- **Categoria:** Desempenho
- **Entrega:** 0.55.0
- **Origem:** o dono, em 2027-01-01: *"gostaria de ter um desempenho tao bom ou semelhante ao de engines populares"*

## A régua

O `medir.bat` do `diorama` abre a cena 9 sem esperar a tela, mede oito multidões, escreve no log e fecha. Duas voltas
seguidas diferem 1%. Para saber se a imagem mudou, o `--foto <cena>` para a cena sempre no mesmo instante, e as fotos de
duas versões se comparam ponto a ponto.

## O que mudou, e quanto deu

Radeon integrada, 1280x720. Milissegundos da placa, com 500 pessoas animadas e com 60 cubos:

| mudança | 500 pessoas | 60 cubos | a imagem |
|---|---|---|---|
| antes | 4,18 | 1,88 | |
| a sombra em 4 leituras de grupo, e não em 16 | 3,25 | 1,58 | idêntica |
| iguais num comando só | 3,25 | 1,56 | idêntica |
| do mais perto para o mais longe | 2,65 | 1,55 | idêntica |
| o halo sobe com 4 leituras, e não 9 | 2,57 | 1,46 | até 2 níveis em 255, no brilho |
| a imagem do `hdr` com metade do peso | 2,23 | 1,14 | até 3 níveis em 255 |

Juntar os iguais quase não ajuda a placa: ajuda o **processador**. Com 4000 cubos, gravar os comandos caiu de 0,79 para
0,14 ms, e com a ordem por distância ficou em 0,18.

## As decisões

- **O número do objeto chega como dado de vértice**, um por corpo, e não pelo `SV_InstanceID`, que no Direct3D sempre
  começa do zero e não diz qual comando é.
- **O quadro começa leve** (`Rampa`): os primeiros comandos levam 1, 2, 4, 8 corpos. A placa do dono travava quando o
  quadro começava com trabalho pesado (task 50), e um comando com mil corpos seria isso de volta.
- **O registro da trava** anota o comando, e não mais cada corpo: `cubo.bin x37`.
- **A task 17 deixou o desenho em lote de fora, por medida**, e a medida dela continua certa: mil corpos custavam 0,24 ms.
  O que mudou foi o alvo.

## Fora

- Materiais que só diferem na cor ainda são comandos separados. Com até 128 materiais isso não aparece na conta.
- Descartar os corpos na própria placa (*GPU culling*). Só compensa com dezenas de milhares.
