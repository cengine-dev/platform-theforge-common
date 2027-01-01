# __TITULO__: para quem vai mexer com um agente

**Antes de escrever qualquer coisa de motor, abra `deps/cengine/AGENTS.md`.** Ele diz que peça resolve o quê, e qual ficha ler. Não
leia o código da cengine nem do casco para saber usá-los: as fichas e o `docs/api/` bastam. Se `deps/` está vazia, rode
`cmake -S . -B out/cmake`.

- As regras ficam em `src/jogo/`, sem incluir nada de `src/platform/` nem do The-Forge. Toda regra nova ganha um teste em `test/`.
- O desenho lê o estado das regras, e não decide nada.
- Arquivo `.cpp` novo em `src/jogo/` ou `src/platform/` entra sozinho nos dois builds.
- Para usar outro módulo da cengine, ligue-o em três lugares: a opção e o `target_link_libraries` no `CMakeLists.txt`, e a propriedade
  no `.vcxproj`.
- `deps/` não se edita. Faltou algo na engine? Diga ao dono.
- Construir: `compilar.bat`. Testar: `cmake --build out/cmake && ctest --test-dir out/cmake`.
- Medir: `CENGINE_PROFILE=15`, e guarde o resultado em `medidas/`. Ver `deps/cengine/docs/medir.md`.
