#pragma once

// CenaDeArquivo — um lugar da `cengine::scene3d` na tela (task 37). EXPERIMENTAL.
//
//     const auto lida = lerCena("cripta.scene");
//     if (!lida) { ... lida.error ... }
//     PacoteDeRecursos daFase;
//     CenaDeArquivo    lugar{ daFase, lida.scene };
//     ...
//     lugar.desenhar(); // entre o `setCamera` e o primeiro texto
//
// So os objetos: cada malha e cada material carregam uma vez, e saem com o pacote. As
// luzes, as caixas e os pontos continuam na `Scene`. Quem sabe se a tocha tremula, ou o
// que e um portao, e o jogo.
//
// Quem inclui liga `<CengineScene3D>true</CengineScene3D>` no `.vcxproj`.

#include <cengine/math3d/Transform.hpp>
#include <cengine/scene3d/Scene.hpp>

#include <map>
#include <string>
#include <vector>

#include "ForgeMesh.h"
#include "PacoteDeRecursos.h"

#include "Common_3/Utilities/Interfaces/IFileSystem.h"

/// Le `assets/scenes/<nome>`: a pasta ao lado da `RD_MESHES`. O erro traz o nome do arquivo.
///
/// **As cenas nao tem uma entrada no PathStatement de proposito.** A que sobra, a
/// `RD_OTHER_FILES`, e por onde o The-Forge acha o `gpu.data`: aponta-la para outra pasta
/// faz a placa de video ser recusada, e o jogo nem abre.
[[nodiscard]] inline cengine::scene3d::Reading lerCena(const char* nome)
{
    const std::string caminho = std::string("../scenes/") + nome;
    FileStream        arquivo = {};
    if (!fsOpenStreamFromPath(RD_MESHES, caminho.c_str(), FM_READ, &arquivo))
    {
        return { {}, std::string(nome) + ": could not open" };
    }
    const ssize_t tamanho = fsGetStreamFileSize(&arquivo);
    std::string   texto(tamanho > 0 ? (size_t)tamanho : 0, '\0');
    texto.resize(fsReadFromStream(&arquivo, texto.data(), texto.size()));
    fsCloseStream(&arquivo);

    auto lida = cengine::scene3d::read(texto);
    if (!lida)
    {
        lida.error = std::string(nome) + ": " + lida.error;
    }
    return lida;
}

class CenaDeArquivo
{
public:
    CenaDeArquivo() = default;

    CenaDeArquivo(PacoteDeRecursos& dono, const cengine::scene3d::Scene& cena)
    {
        std::map<std::string, forgemesh::MaterialHandle> materiais;
        for (const auto& m: cena.materials)
        {
            forgemesh::MaterialDesc desc = {};
            desc.baseColorPath = m.colorMap.empty() ? nullptr : m.colorMap.c_str();
            desc.normalPath = m.normalMap.empty() ? nullptr : m.normalMap.c_str();
            desc.baseColorFactor[0] = m.tint.x;
            desc.baseColorFactor[1] = m.tint.y;
            desc.baseColorFactor[2] = m.tint.z;
            desc.opacity = m.opacity;
            materiais[m.name] = dono.loadMaterial(desc);
        }
        std::map<std::string, forgemesh::Handle> malhas;
        for (const auto& o: cena.objects)
        {
            const auto [malha, nova] = malhas.try_emplace(o.mesh, forgemesh::kSemMalha);
            if (nova)
            {
                malha->second = dono.loadMesh(o.mesh.c_str());
            }
            const auto material = materiais.find(o.material);
            m_desenhos.push_back({ malha->second,
                                   material == materiais.end() ? forgemesh::kSemMaterial : material->second,
                                   cengine::math3d::matrix(o.transform) });
        }
    }

    void desenhar() const
    {
        for (const Desenho& d: m_desenhos)
        {
            forgemesh::draw(d.malha, d.onde, d.material);
        }
    }

private:
    struct Desenho
    {
        forgemesh::Handle         malha = forgemesh::kSemMalha;
        forgemesh::MaterialHandle material = forgemesh::kSemMaterial;
        cengine::math3d::Mat4     onde = {};
    };

    std::vector<Desenho> m_desenhos;
};
