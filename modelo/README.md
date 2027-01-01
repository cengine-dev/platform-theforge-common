# __TITULO__

Feito com a [cengine](https://github.com/cengine-dev/cengine) e o
[platform-theforge-common](https://github.com/cengine-dev/platform-theforge-common), a partir do `modelo/` dele.

| tecla | |
|---|---|
| setas | andar e empurrar |
| R | de novo |
| Esc | sair |

## Construir

Precisa de `The-Forge` na pasta ao lado, com a solution `Unit_Tests` compilada em Release, do Visual Studio com C++ e do CMake.

```bat
compilar.bat
```

Os testes das regras, sem abrir o jogo:

```sh
cmake -S . -B out/cmake && cmake --build out/cmake && ctest --test-dir out/cmake
```

## Onde está cada coisa

```
src/jogo/       as regras, sem tela e com testes
src/platform/   o que desenha e lê o teclado
src/main.cpp    o que o jogo liga no casco
assets/         modelos e lugares
deps/           a cengine e o casco, nas versões do CMakeLists.txt. Não mexa: é baixado
```
