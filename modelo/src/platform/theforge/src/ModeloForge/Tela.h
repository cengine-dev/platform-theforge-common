#pragma once

// O jogo na tela: le o teclado, avanca o `Mundo` e o desenha. Nenhuma regra mora aqui.

#include "jogo/Mundo.h"

#include "PacoteDeRecursos.h"

#include <cengine/core/IGameManager.hpp>
#include <cengine/input/Keyboard.hpp>

namespace jogo {

class Tela final : public cengine::core::IGameManager
{
public:
    explicit Tela(cengine::input::Keyboard& teclado) : m_teclado(teclado) {}

    void onEnter() override; ///< o laco chama a cada volta: carrega so na primeira
    void input() override;
    void update(cengine::core::Seconds dt) override;
    void render() override;
    void onExit() override {}
    void cleanup() override {} // o pacote se solta sozinho

    [[nodiscard]] bool shouldExit() const override { return m_sair; }

private:
    cengine::input::Keyboard& m_teclado;
    Mundo                     m_mundo;
    bool                      m_carregou = false;
    bool                      m_sair = false;

    PacoteDeRecursos          m_recursos;
    forgemesh::Handle         m_cubo = forgemesh::kSemMalha;
    forgemesh::Handle         m_capsula = forgemesh::kSemMalha;
    forgemesh::MaterialHandle m_chao = forgemesh::kSemMaterial;
    forgemesh::MaterialHandle m_parede = forgemesh::kSemMaterial;
    forgemesh::MaterialHandle m_area = forgemesh::kSemMaterial;
    forgemesh::MaterialHandle m_caixa = forgemesh::kSemMaterial;
    forgemesh::MaterialHandle m_jogador = forgemesh::kSemMaterial;
};

} // namespace jogo
