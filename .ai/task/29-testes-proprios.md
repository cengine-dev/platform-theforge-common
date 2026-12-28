# 29 - O casco com testes próprios

- **Status:** done (0.31.2)
- **Categoria:** Plataforma / Infra
- **Plano de saúde (cengine):** etapa 2

## O problema

As cinco peças testáveis do casco eram testadas no `diorama`. Uma mudança aqui só era
conferida se alguém rodasse o outro repositório contra a versão certa.

## O que entrou

- As cinco suítes (31 testes) em `test/`, com CI em Linux e Windows.
- `test/projeto-antigo.ps1`: um consumidor como os 13 projetos antigos.

## Decisões

- **O CMake mora em `test/`, e não na raiz.** Na raiz, o `diorama` e a arena passariam
  a compilar a suíte ao baixar o casco.
- **O script linka, e não só compila.** Um `.cpp` novo no casco compila bem e só falta
  na hora do link. As duas quebras foram provocadas de propósito, e ele acusou as duas.
- **Desenho continua fora do CI:** depende do The-Forge e de uma placa de vídeo.
