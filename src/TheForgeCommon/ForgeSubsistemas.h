#pragma once

// ForgeSubsistemas — memoria, arquivos e log do The-Forge, na ordem certa (task 36).
//
//     int main()
//     {
//         const SubsistemasDoForge forge{ "MeuJogo" };
//         if (!forge.abriu())
//         {
//             return EXIT_FAILURE;
//         }
//         ... as cenas, a engine, o start()
//     }
//
// **Declare antes de tudo no `main`.** O C++ destroi na ordem contraria: a engine e as
// cenas vao embora primeiro, e so entao estes fecham. Ao contrario, elas devolveriam
// memoria a quem ja fechou.
//
// So um arquivo do programa pode incluir este: ele exporta os dois simbolos do Agility
// SDK, e num segundo o link falha por simbolo repetido.

#include <filesystem>
#include <string>
#include <system_error>

#include "Common_3/OS/Interfaces/IOperatingSystem.h" // UINT
#include "Common_3/Utilities/Interfaces/IFileSystem.h"
#include "Common_3/Utilities/Interfaces/ILog.h"

// Do IMemory.h, que redefine `new` e `malloc` e por isso teria de ser o ultimo include
// de quem incluisse este.
extern "C"
{
    bool initMemAlloc(const char* appName);
    void exitMemAlloc(void);
}

// Ativam o Agility SDK do D3D12 (D3D12Core.dll ao lado do exe). No The-Forge quem faz
// isto e o DEFINE_APPLICATION_MAIN, que o casco nao usa.
extern "C"
{
    __declspec(dllexport) extern const UINT  D3D12SDKVersion = D3D12_AGILITY_SDK_VERSION;
    __declspec(dllexport) extern const char* D3D12SDKPath = "";
}

/// O The-Forge apaga o registro ao abrir, e o de uma partida que travou sumia na seguinte.
/// Guarda os cinco anteriores ao lado do executavel: `<nome>.1.log` e o mais novo.
///
/// Sem erro: ainda nao ha log onde escrever, e perder um registro velho nao impede de jogar.
inline void guardarRegistros(const char* nome)
{
    wchar_t exe[MAX_PATH] = {};
    if (const DWORD n = GetModuleFileNameW(NULL, exe, MAX_PATH); n == 0 || n == MAX_PATH)
    {
        return;
    }
    const std::filesystem::path pasta = std::filesystem::path(exe).parent_path();
    const auto arquivo = [&](const int i) {
        return pasta / (std::string(nome) + (i == 0 ? "" : "." + std::to_string(i)) + ".log");
    };
    for (int i = 4; i >= 0; --i)
    {
        std::error_code ignorado;
        std::filesystem::rename(arquivo(i), arquivo(i + 1), ignorado); // por cima do que houver
    }
}

class SubsistemasDoForge
{
public:
    /// O log cai ao lado do executavel, com este nome. Os anteriores ficam: ver
    /// `guardarRegistros`.
    explicit SubsistemasDoForge(const char* nome): m_memoria(initMemAlloc(nome))
    {
        if (m_memoria)
        {
            FileSystemInitDesc desc = {};
            desc.pAppName = nome;
            m_arquivos = initFileSystem(&desc);
        }
        if (m_arquivos)
        {
            guardarRegistros(nome);
            initLog(nome, DEFAULT_LOG_LEVEL);
        }
    }
    ~SubsistemasDoForge()
    {
        if (m_arquivos)
        {
            exitLog();
            exitFileSystem();
        }
        if (m_memoria)
        {
            exitMemAlloc();
        }
    }
    SubsistemasDoForge(const SubsistemasDoForge&) = delete;
    SubsistemasDoForge& operator=(const SubsistemasDoForge&) = delete;

    [[nodiscard]] bool abriu() const { return m_arquivos; }

private:
    bool m_memoria = false;
    bool m_arquivos = false;
};
