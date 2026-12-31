#pragma once

// FerramentasDoDirect3D — o que se pede ao Direct3D ANTES de abrir a placa. Serve ao registro da trava e a
// conferencia dos comandos.

#include <d3d12.h>

namespace forged3d {

/// `nullptr` se este Windows nao a tem. Quem pede solta, com `Release`.
template <typename Ferramenta>
[[nodiscard]] Ferramenta* pedirFerramenta()
{
    const HMODULE d3d12 = LoadLibraryW(L"d3d12.dll"); // fica aberta: a placa usa a mesma
    const auto    pedir = d3d12 ? (PFN_D3D12_GET_DEBUG_INTERFACE)(void*)GetProcAddress(d3d12, "D3D12GetDebugInterface") : nullptr;
    Ferramenta*   ferramenta = nullptr;
    return pedir && SUCCEEDED(pedir(__uuidof(Ferramenta), (void**)&ferramenta)) ? ferramenta : nullptr;
}

} // namespace forged3d
