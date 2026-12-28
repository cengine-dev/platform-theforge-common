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

class SubsistemasDoForge
{
public:
    /// O log cai ao lado do executavel, com este nome.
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
