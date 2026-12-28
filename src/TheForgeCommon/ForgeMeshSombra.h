#pragma once

// ForgeMeshSombra — o mapa de sombra do `forgemesh` (task 32).
//
// Peca INTERNA: quem desenha inclui so o `ForgeMesh.h`.

#include "ForgeMeshEstado.h"

namespace forgemesh {

namespace detalhe {

/// Deixa o mapa de sombra pronto para escrever ou para ler. Nada a fazer se ja esta.
inline void levarMapaPara(const ResourceState estado)
{
    if (gMapaDeSombraRT != NULL && gEstadoDoMapa != estado)
    {
        RenderTargetBarrier barreira = { gMapaDeSombraRT, gEstadoDoMapa, estado };
        cmdResourceBarrier(gCmd, 0, NULL, 0, NULL, 1, &barreira);
        gEstadoDoMapa = estado;
    }
}

} // namespace detalhe

} // namespace forgemesh
