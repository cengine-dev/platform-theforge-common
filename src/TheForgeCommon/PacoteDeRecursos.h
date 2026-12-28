#pragma once

// PacoteDeRecursos — o que se carrega junto sai junto (task 34).
//
//     PacoteDeRecursos cripta;
//     const auto chao = cripta.loadMesh("cripta.bin");
//     const auto rig  = cripta.loadRig("gigante/skeleton.ozz");
//     ...
//     cripta.unload();
//
// Os metodos tem o nome e o retorno das funcoes do `forgemesh` e do `forgeanim`: os
// handles sao os mesmos, e desenhar nao muda. O que o pacote acrescenta e a lista, para
// que ninguem precise lembrar de cada um. Esquecer um `unload` nao da erro: a memoria so
// cresce a cada fase.
//
// **Ele nao e um gerente de recursos.** Nao procura por nome, nao divide nada entre
// pacotes e nao sabe se o arquivo ja foi carregado por outro. O que vale para o jogo
// todo mora num pacote que dura o jogo todo.
//
// Trocar de pacote no mesmo quadro ocupa as vagas dos dois por alguns quadros (ver o
// `forgemesh::unloadMesh`). Para nunca ter os dois na memoria, com a tela preta:
//
//     1. `unload()`, e o quadro acaba;
//     2. nos seguintes, esperar `forgemesh::lastFrameStats().esperandoGpu == 0`;
//     3. carregar o novo.
//
// E o que fazem a arena (`trocarCenario`) e a cena 11 do `diorama`, cada uma com o seu
// laco: a cena mede cada passo, e tambem mostra a ordem contraria.

#include <vector>

#include "ForgeMesh.h"
#if defined(THEFORGE_COMMON_SKELETON)
#include "ForgeAnimation.h"
#endif

class PacoteDeRecursos
{
public:
    PacoteDeRecursos() = default;
    /// Seguro tambem depois de o casco fechar: os handles ja nao valem, e nada acontece.
    ~PacoteDeRecursos() { unload(); }
    PacoteDeRecursos(const PacoteDeRecursos&) = delete; // dois donos soltariam duas vezes
    PacoteDeRecursos& operator=(const PacoteDeRecursos&) = delete;

    [[nodiscard]] forgemesh::Handle loadMesh(const char* binPath)
    {
        return guardar(m_malhas, forgemesh::loadMesh(binPath));
    }
    [[nodiscard]] forgemesh::Handle loadSkinnedMesh(const char* binPath)
    {
        return guardar(m_malhas, forgemesh::loadSkinnedMesh(binPath));
    }
    [[nodiscard]] forgemesh::MaterialHandle loadMaterial(const forgemesh::MaterialDesc& material)
    {
        return guardar(m_materiais, forgemesh::loadMaterial(material));
    }
    [[nodiscard]] forgemesh::MaterialHandle loadColor(const float r, const float g, const float b,
                                                      const float opacity = 1.0f)
    {
        return guardar(m_materiais, forgemesh::loadColor(r, g, b, opacity));
    }

#if defined(THEFORGE_COMMON_SKELETON)
    [[nodiscard]] forgeanim::RigHandle loadRig(const char* arquivo)
    {
        return guardar(m_rigs, forgeanim::loadRig(arquivo));
    }
    [[nodiscard]] forgeanim::ClipHandle loadClip(const char* arquivo)
    {
        return guardar(m_clipes, forgeanim::loadClip(arquivo));
    }
    /// Um ator pode ser destruido antes, com o `forgeanim::destroyActor`: o inimigo que
    /// caiu nao espera a fase acabar.
    [[nodiscard]] forgeanim::ActorHandle createActor(const forgeanim::RigHandle rig, const forgeanim::ClipHandle* clipes,
                                                     const uint32_t quantos)
    {
        std::erase_if(m_atores, [](const auto h) { return forgeanim::detalhe::ator(h) == NULL; });
        return guardar(m_atores, forgeanim::createActor(rig, clipes, quantos));
    }
#endif

    /// Solta tudo: os atores primeiro, que prendem os esqueletos e os clipes. O pacote
    /// fica vazio e pode carregar de novo.
    ///
    /// False se algum esqueleto ou clipe ficou, preso por um ator criado FORA do pacote.
    /// Ele continua aqui, e o proximo `unload` tenta outra vez.
    bool unload()
    {
#if defined(THEFORGE_COMMON_SKELETON)
        for (const forgeanim::ActorHandle h: m_atores)
        {
            forgeanim::destroyActor(h);
        }
        m_atores.clear();
        std::erase_if(m_clipes, [](const auto h) { return forgeanim::unloadClip(h) || forgeanim::detalhe::clipe(h) == NULL; });
        std::erase_if(m_rigs, [](const auto h) { return forgeanim::unloadRig(h) || forgeanim::detalhe::rig(h) == NULL; });
#endif
        for (const forgemesh::Handle h: m_malhas)
        {
            forgemesh::unloadMesh(h);
        }
        m_malhas.clear();
        for (const forgemesh::MaterialHandle h: m_materiais)
        {
            forgemesh::unloadMaterial(h);
        }
        m_materiais.clear();
#if defined(THEFORGE_COMMON_SKELETON)
        return m_clipes.empty() && m_rigs.empty();
#else
        return true;
#endif
    }

private:
    /// O que nao carregou (o log ja disse) nao entra na lista.
    static uint32_t guardar(std::vector<uint32_t>& lista, const uint32_t handle)
    {
        if (handle != TabelaDeRecursos::kInvalido)
        {
            lista.push_back(handle);
        }
        return handle;
    }

    std::vector<uint32_t> m_malhas;
    std::vector<uint32_t> m_materiais;
#if defined(THEFORGE_COMMON_SKELETON)
    std::vector<uint32_t> m_rigs;
    std::vector<uint32_t> m_clipes;
    std::vector<uint32_t> m_atores;
#endif
};
