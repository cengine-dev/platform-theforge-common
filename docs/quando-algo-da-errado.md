# Ficha de uso: quando algo dá errado

O que o registro do jogo (`<Jogo>.log`, ao lado do executável) sabe dizer, e como pedir mais. Os cinco anteriores ficam
guardados, de `.1` a `.5`. **Leia todos:** a queda pode ter sido duas aberturas atrás.

## 1. O jogo engasga: o quadro lento

Nada a ligar. Todo quadro acima de 25 ms vira uma linha, com a parte que demorou:

```text
[wm] quadro 63 lento: 28.5 ms (janela 0.0, placa 10.4, jogo 18.0, envio 0.0, tela 0.0), processador 0 ms
```

"jogo" alto é o nosso código, e "placa" alta é desenho demais. O tempo da placa em cada parte está na ficha de
[luz e cor](luz-e-cor.md).

## 2. A placa de vídeo trava: `registroDaTrava`

**Para que serve.** Quando ela para de responder, o Windows só diz que parou. Com isto, o log diz em que desenho.

```cpp
desc.registroDaTrava = true;                  // no main, antes de abrir a janela
```

```text
[wm] a placa de video parou de responder (0x887A0006): o jogo vai fechar
[trava] parou no meio de um quadro, em 'sombra': de 'fosso/lajes.bin' a 'guerreiro.bin' (14 a 59 de 133)
```

Ela faz vários desenhos ao mesmo tempo: a linha diz do primeiro ao último em andamento.

| o que se vê em várias quedas | aponta para |
|---|---|
| sempre no mesmo desenho, ou na mesma parte do quadro | essa parte |
| cada vez num lugar | a máquina |
| memória que já foi solta | um defeito nosso |

**Quanto custa.** Cerca de 0,2 ms em 150 desenhos. Deixe ligado: a trava é rara, e ligar depois dela não adianta.

**Cuidado.** Uma queda só não prova nada. E a trava vem em rajadas: para saber se uma mudança a resolveu, reveze a versão
nova e a velha dentro da mesma rajada.

## 3. Um comando errado: `conferirComandos`

**Para que serve.** O Direct3D confere cada comando que mandamos, e o log diz os errados, uma vez por tipo.

```cpp
desc.conferirComandos = __argc > 1 && std::string(__argv[1]) == "--conferir";   // só quando se pede
```

```text
[conferir] ligado: cada comando sera conferido
[conferir] ERRO 527: ID3D12CommandList::ResourceBarrier: Before state ... of resource 'mapa de prova' ...
[conferir] ao fechar: problemas: 527 (1x)
```

Ele também confere no instante da trava, antes de o jogo fechar.

**Quando não usar.** No jogo que se entrega: dá mais trabalho ao processador. A `arena` seguiu a 60 quadros com ele ligado.

**Cuidado.** Precisa das "Ferramentas gráficas" do Windows, um recurso opcional. Sem elas o jogo abre igual, e o log diz
que nada foi conferido. O aviso 820, da cor de limpeza da tela, é inofensivo.
