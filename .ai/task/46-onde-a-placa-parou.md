# 46 - Onde a placa parou

- **Status:** done (0.48.0), visto em 2026-12-30
- **Categoria:** Plataforma
- **Roteiro da primeira pessoa (cengine):** etapa 1

Quando a placa de vídeo para de responder, o Windows diz só que parou. Agora o registro diz em que desenho:

```
[trava] parou no meio de um quadro, em 'opacos': 'fosso/lajes.bin' (37 de 112)
```

Quem liga é o jogo, com `registroDaTrava` na desc. Antes de cada desenho a placa escreve dois números, um ao chegar nele e
outro quando tudo o que veio antes acabou. Como ela faz vários ao mesmo tempo, o registro diz do primeiro ao último em
andamento.

## Por que não o recurso do Windows

O roteiro previa o DRED, que faz parecido. Numa queda pedida pelo programa ele não entrega o histórico, nem na placa de
verdade: só o daria numa trava real, e não haveria como conferir antes. Dele ficou o aviso de que a placa leu memória já
solta, com o nome do arquivo. **Esse aviso também só se confere numa trava real.**

## Como se conferiu

- Num programa à parte, na placa simulada pelo processador: um cálculo sem fim no meio de 216 marcas. O registro apontou
  o culpado, e mais ninguém.
- Na mesma placa, a conexão derrubada no meio de um lote de cópias: apontou a cópia em andamento.
- A cada abertura o log diz quantas marcas a placa anotou no primeiro quadro. Um registro mudo se descobre ali, e não na
  trava.
- Numa trava de verdade, **não**: não se provocou nenhuma.

## Quanto custa

150 desenhos simples, na placa do dono: de 0,485 para 0,706 ms, e 0,006 ms de processador. São 0,0015 ms por desenho. Na
`arena` não aparece: a fase 7 levou 3,21 ms com ele e 3,30 sem, dentro da variação de uma partida para outra.

## Como ler

| o registro diz | aponta para |
|---|---|
| a placa leu memória que não podia | defeito nosso |
| sempre o mesmo desenho, ou a mesma parte | suspeita nossa, e já se sabe onde procurar |
| cada vez um lugar | a máquina |
| nenhum quadro estava no meio | a carga de arquivos, a troca da tela, ou a máquina |
