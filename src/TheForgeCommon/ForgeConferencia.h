#pragma once

// ForgeConferencia — o Direct3D confere cada comando nosso, e o log diz o que esta errado (task 50).
//
// Com `TheForgeWindowDesc::conferirComandos`, o log ganha, uma vez para cada tipo de problema:
//
//     [conferir] ERRO 538: Resource state (0x4: ...) of resource 'mapa de sombra' is invalid for use as ...
//
// E uma ferramenta de quem faz o jogo: da mais trabalho ao processador. Precisa das "Ferramentas graficas" do
// Windows, um recurso opcional dele. Sem elas o jogo abre igual, e o log diz que nao conferiu.
//
// Sem The-Forge: so o Direct3D. Quem escreve no log e o `TheForgeWindowManager`.

#include <d3d12.h>

#include <map>
#include <string>
#include <vector>

namespace forgeconferencia {

class Conferencia
{
public:
    /// Antes de abrir a placa. `false` se o Windows nao tem a ferramenta.
    bool pedir()
    {
        const HMODULE d3d12 = LoadLibraryW(L"d3d12.dll"); // fica aberta: a placa usa a mesma
        const auto    abrir = d3d12 ? (PFN_D3D12_GET_DEBUG_INTERFACE)(void*)GetProcAddress(d3d12, "D3D12GetDebugInterface") : nullptr;
        ID3D12Debug*  ferramenta = nullptr;
        if (!abrir || FAILED(abrir(__uuidof(ID3D12Debug), (void**)&ferramenta)))
        {
            return false;
        }
        ferramenta->EnableDebugLayer();
        ferramenta->Release();
        return true;
    }

    /// Com a placa aberta. `false` se ela abriu sem a conferencia.
    bool iniciar(ID3D12Device* placa)
    {
        if (FAILED(placa->QueryInterface(__uuidof(ID3D12InfoQueue), (void**)&m_fila)))
        {
            m_fila = nullptr;
            return false;
        }
        // So o que e problema: cada recurso criado e solto tambem gera uma mensagem.
        D3D12_MESSAGE_SEVERITY fora[] = { D3D12_MESSAGE_SEVERITY_INFO, D3D12_MESSAGE_SEVERITY_MESSAGE };
        D3D12_INFO_QUEUE_FILTER filtro = {};
        filtro.DenyList.NumSeverities = 2;
        filtro.DenyList.pSeverityList = fora;
        m_fila->PushStorageFilter(&filtro);
        return true;
    }

    [[nodiscard]] bool ligada() const { return m_fila != nullptr; }

    /// O que ha de novo desde a ultima vez. Cada tipo de problema aparece uma vez so; os outros se contam.
    [[nodiscard]] std::vector<std::string> novidades()
    {
        std::vector<std::string> frases;
        if (!m_fila)
        {
            return frases;
        }
        const UINT64 quantas = m_fila->GetNumStoredMessages();
        for (UINT64 i = 0; i < quantas; ++i)
        {
            SIZE_T tamanho = 0;
            m_fila->GetMessage(i, nullptr, &tamanho);
            m_espaco.resize(tamanho);
            auto* mensagem = (D3D12_MESSAGE*)m_espaco.data();
            if (tamanho == 0 || FAILED(m_fila->GetMessage(i, mensagem, &tamanho)))
            {
                continue;
            }
            if (++m_vezes[mensagem->ID] == 1)
            {
                const bool grave = mensagem->Severity != D3D12_MESSAGE_SEVERITY_WARNING;
                frases.push_back(std::string(grave ? "ERRO " : "aviso ") + std::to_string((int)mensagem->ID) + ": " + mensagem->pDescription);
            }
        }
        if (quantas > 0)
        {
            m_fila->ClearStoredMessages();
        }
        return frases;
    }

    /// Para o fim: "nenhum problema", ou quantas vezes cada um apareceu.
    [[nodiscard]] std::string resumo() const
    {
        std::string contas;
        for (const auto& [id, vezes] : m_vezes)
        {
            contas += (contas.empty() ? "" : ", ") + std::to_string((int)id) + " (" + std::to_string(vezes) + "x)";
        }
        return contas.empty() ? "nenhum problema" : "problemas: " + contas;
    }

    void sair()
    {
        if (m_fila)
        {
            m_fila->Release();
            m_fila = nullptr;
        }
    }

private:
    ID3D12InfoQueue*                m_fila = nullptr;
    std::map<D3D12_MESSAGE_ID, int> m_vezes;
    std::vector<unsigned char>      m_espaco;
};

/// A do processo: ha uma placa.
inline Conferencia& placa()
{
    static Conferencia conferencia;
    return conferencia;
}

} // namespace forgeconferencia
