#pragma once

// ForgeTrava — faz a placa anotar onde esta, e le as anotacoes quando ela para. O que se le esta no
// `RegistroDaTrava.h`.
//
// As anotacoes ficam em memoria **do programa**, emprestada a placa: quando ela cai, o que era dela se
// perde, e isto nao.
//
// O Windows tem um recurso parecido, o DRED. Dele so se usa o aviso de que a placa leu memoria ja solta.
// O historico de comandos ele so entrega numa trava de verdade, e por isso nao ha como o conferir antes.
//
// **Desligado, nada aqui custa:** cada marca e uma comparacao.

#include "RegistroDaTrava.h"

#include <d3d12.h>

#include <cstdio>
#include <string>
#include <vector>

namespace forgetrava {

class RegistroDaPlaca
{
public:
    /// Antes de abrir a placa: o Windows so vigia a memoria de quem pede antes.
    void ligar()
    {
        m_ligado = true;
        const HMODULE d3d12 = LoadLibraryW(L"d3d12.dll"); // fica aberta: a placa usa a mesma
        const auto    pedir = d3d12 ? (PFN_D3D12_GET_DEBUG_INTERFACE)(void*)GetProcAddress(d3d12, "D3D12GetDebugInterface") : nullptr;
        ID3D12DeviceRemovedExtendedDataSettings* ajuste = nullptr;
        if (pedir && SUCCEEDED(pedir(__uuidof(ID3D12DeviceRemovedExtendedDataSettings), (void**)&ajuste)))
        {
            ajuste->SetPageFaultEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
            ajuste->Release();
        }
    }

    /// Com a placa aberta. `false` se ela nao aceita anotar: o jogo segue, sem registro.
    bool iniciar(ID3D12Device* placa, const uint32_t quadros)
    {
        if (!m_ligado)
        {
            return true;
        }
        m_ligado = false;
        constexpr SIZE_T kTamanho = 64 * 1024; // o menor que a placa aceita
        m_notas = (volatile uint32_t*)VirtualAlloc(nullptr, kTamanho, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        ID3D12Device3* nova = nullptr;
        if (!m_notas || FAILED(placa->QueryInterface(__uuidof(ID3D12Device3), (void**)&nova)))
        {
            return false;
        }
        D3D12_RESOURCE_DESC desc = {};
        desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        desc.Width = kTamanho;
        desc.Height = 1;
        desc.DepthOrArraySize = 1;
        desc.MipLevels = 1;
        desc.SampleDesc.Count = 1;
        desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_CROSS_ADAPTER;
        const bool deu = SUCCEEDED(nova->OpenExistingHeapFromAddress((const void*)m_notas, __uuidof(ID3D12Heap), (void**)&m_emprestada)) &&
                         SUCCEEDED(nova->CreatePlacedResource(m_emprestada, 0, &desc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                                              __uuidof(ID3D12Resource), (void**)&m_buffer));
        nova->Release();
        if (!deu)
        {
            sair();
            return false;
        }
        m_quadros.resize(quadros);
        m_ligado = true;
        return true;
    }

    /// Com a placa ja livre: solta a memoria.
    void sair()
    {
        m_ligado = false;
        if (m_buffer)
        {
            m_buffer->Release();
        }
        if (m_emprestada)
        {
            m_emprestada->Release();
        }
        if (m_notas)
        {
            VirtualFree((void*)m_notas, 0, MEM_RELEASE);
        }
        m_buffer = nullptr;
        m_emprestada = nullptr;
        m_notas = nullptr;
    }

    [[nodiscard]] bool ligado() const { return m_ligado; }

    /// Para conferir o registro: o casco derruba a conexao do programa no meio do proximo quadro. Ver `derrubar`.
    void pedirQueda() { m_queda = true; }
    [[nodiscard]] bool quedaPedida() const { return m_queda; }

    /// O comeco de um quadro. A placa ja acabou o que usou este `indice`.
    ///
    /// Devolve `true` uma vez, no primeiro quadro que ela terminou: `resumo` diz entao se ela anota
    /// mesmo. Sem isso, um registro mudo so se descobriria na trava.
    bool abrir(ID3D12GraphicsCommandList* lista, const uint32_t indice)
    {
        if (!m_ligado)
        {
            return false;
        }
        const bool primeiro = !m_conferido && !m_quadros[indice].empty();
        if (primeiro)
        {
            m_conferido = true;
            m_resumo = contagem(indice);
        }
        // A mesma lista, vista pela versao que sabe anotar. O The-Forge faz igual no `cmdWriteMarker`.
        m_lista = (ID3D12GraphicsCommandList2*)lista;
        m_atual = indice;
        m_usadas = 0;
        m_notas[indice * 2] = 0;
        m_notas[indice * 2 + 1] = 0;
        trecho("inicio");
        return primeiro;
    }
    [[nodiscard]] const std::string& resumo() const { return m_resumo; }

    /// Daqui em diante, os desenhos sao desta parte do quadro.
    void trecho(const char* nome)
    {
        if (m_ligado)
        {
            marcar(nome, true);
        }
    }
    /// O proximo desenho e deste objeto.
    void objeto(const std::string& nome)
    {
        if (m_ligado)
        {
            marcar(nome.c_str(), false);
        }
    }
    /// A ultima coisa do quadro.
    void fechar()
    {
        trecho("fim");
        if (m_ligado)
        {
            m_quadros[m_atual].resize(m_usadas); // o que sobrou de um quadro maior
        }
    }

    /// O nome com que um recurso aparece se a placa o ler depois de solto.
    void nomear(ID3D12Object* recurso, const char* nome) const
    {
        if (m_ligado && recurso && nome)
        {
            recurso->SetName(std::wstring(nome, nome + std::char_traits<char>::length(nome)).c_str());
        }
    }

    /// O que se sabe da queda, uma frase por item. So depois dela.
    [[nodiscard]] std::vector<std::string> ler(ID3D12Device* placa) const
    {
        if (!m_ligado)
        {
            return {};
        }
        std::vector<std::string> frases;
        std::string              contas;
        for (uint32_t i = 0; i < m_quadros.size(); ++i)
        {
            contas += (i ? ", " : "") + contagem(i);
            const std::string lugar = onde({ m_quadros[i], m_notas[i * 2], m_notas[i * 2 + 1] });
            if (!lugar.empty())
            {
                frases.push_back("parou no meio de um quadro, " + lugar);
            }
        }
        if (frases.empty())
        {
            frases.push_back("nenhum quadro estava no meio (" + contas + "): parou fora do desenho, como numa copia ou na troca da tela");
        }
        lerMemoria(placa, frases);
        return frases;
    }

private:
    /// "112 de 112 marcas": ate onde a placa terminou.
    [[nodiscard]] std::string contagem(const uint32_t i) const
    {
        return std::to_string(m_notas[i * 2 + 1]) + " de " + std::to_string(m_quadros[i].size()) + " marcas";
    }

    void marcar(const char* nome, const bool trecho)
    {
        std::vector<Marca>& marcas = m_quadros[m_atual];
        if (m_usadas == marcas.size())
        {
            marcas.emplace_back();
        }
        marcas[m_usadas].nome = nome; // a vaga e a do quadro passado: sem pedir memoria
        marcas[m_usadas].trecho = trecho;
        ++m_usadas;

        const D3D12_GPU_VIRTUAL_ADDRESS          onde = m_buffer->GetGPUVirtualAddress() + m_atual * 2 * sizeof(uint32_t);
        const D3D12_WRITEBUFFERIMMEDIATE_PARAMETER notas[2] = { { onde, m_usadas }, { onde + sizeof(uint32_t), m_usadas } };
        // A primeira se escreve ao chegar aqui, e a segunda quando tudo o que veio antes acabou.
        static constexpr D3D12_WRITEBUFFERIMMEDIATE_MODE kQuando[2] = { D3D12_WRITEBUFFERIMMEDIATE_MODE_MARKER_IN,
                                                                        D3D12_WRITEBUFFERIMMEDIATE_MODE_MARKER_OUT };
        m_lista->WriteBufferImmediate(2, notas, kQuando);
    }

    static void lerMemoria(ID3D12Device* placa, std::vector<std::string>& frases)
    {
        ID3D12DeviceRemovedExtendedData* dados = nullptr;
        if (FAILED(placa->QueryInterface(__uuidof(ID3D12DeviceRemovedExtendedData), (void**)&dados)))
        {
            return;
        }
        D3D12_DRED_PAGE_FAULT_OUTPUT memoria = {};
        if (SUCCEEDED(dados->GetPageFaultAllocationOutput(&memoria)) && memoria.PageFaultVA != 0)
        {
            char texto[96] = {};
            std::snprintf(texto, sizeof(texto), "a placa leu memoria que nao podia, em 0x%llX: DEFEITO DO JOGO",
                          (unsigned long long)memoria.PageFaultVA);
            frases.emplace_back(texto);
            listar("  solto ha pouco: ", memoria.pHeadRecentFreedAllocationNode, frases);
            listar("  ainda existe: ", memoria.pHeadExistingAllocationNode, frases);
        }
        dados->Release();
    }

    static void listar(const char* que, const D3D12_DRED_ALLOCATION_NODE* no, std::vector<std::string>& frases)
    {
        for (int i = 0; no && i < 8; no = no->pNext, ++i)
        {
            std::string nome;
            for (const wchar_t* c = no->ObjectNameW; c && *c; ++c)
            {
                nome += *c < 128 ? (char)*c : '?';
            }
            frases.push_back(que + (nome.empty() ? std::string("(sem nome)") : nome));
        }
    }

    bool                            m_ligado = false;
    bool                            m_queda = false;
    bool                            m_conferido = false;
    std::string                     m_resumo;
    volatile uint32_t*              m_notas = nullptr; // por quadro: ate onde comecou, ate onde terminou
    ID3D12Heap*                     m_emprestada = nullptr;
    ID3D12Resource*                 m_buffer = nullptr;
    ID3D12GraphicsCommandList2*     m_lista = nullptr;
    std::vector<std::vector<Marca>> m_quadros;
    uint32_t                        m_atual = 0;
    uint32_t                        m_usadas = 0;
};

/// A do processo: ha uma janela, e uma placa.
inline RegistroDaPlaca& placa()
{
    static RegistroDaPlaca registro;
    return registro;
}

/// Simula a queda, para conferir o registro: cai so a conexao deste programa, e a placa nao trava.
inline void derrubar(ID3D12Device* qual)
{
    ID3D12Device5* nova = nullptr;
    if (SUCCEEDED(qual->QueryInterface(__uuidof(ID3D12Device5), (void**)&nova)))
    {
        nova->RemoveDevice();
        nova->Release();
    }
}

} // namespace forgetrava
