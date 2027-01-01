#pragma once

// As regras, sem nada de tela: por isso se testam sem abrir o jogo. Aqui: levar as caixas para dentro da area verde.

#include <cengine/collision3d/Shapes.hpp>
#include <cengine/physics3d/World.hpp>

#include <vector>

namespace jogo {

using cengine::math3d::Vec3;

class Mundo
{
public:
    static constexpr float kAltura = 1.8f;
    static constexpr float kRaio = 0.4f;
    static constexpr float kCaixa = 0.5f; ///< metade do lado

    Mundo();

    /// `direcao` no plano do chao, no mundo. Zero: parado.
    void avancar(const Vec3& direcao, float dt);

    [[nodiscard]] Vec3  jogador() const { return m_pes; } ///< onde ficam os pes
    [[nodiscard]] float giro() const { return m_giro; }   ///< para onde olha, em volta de Y
    [[nodiscard]] int   entregues() const;
    [[nodiscard]] bool  venceu() const { return entregues() == static_cast<int>(m_caixas.size()); }

    [[nodiscard]] const std::vector<cengine::collision3d::Aabb>& lugar() const { return m_lugar; } ///< o primeiro e o chao
    [[nodiscard]] const cengine::collision3d::Aabb&              area() const { return m_area; }
    [[nodiscard]] const cengine::physics3d::World&               corpos() const { return m_fisica; }

private:
    std::vector<cengine::collision3d::Aabb> m_lugar;
    cengine::collision3d::Aabb              m_area;
    cengine::physics3d::World               m_fisica;
    std::vector<cengine::physics3d::BodyId> m_caixas;
    std::vector<cengine::collision3d::Obb>  m_soltas; ///< as caixas, para o `walk`
    Vec3                                    m_pes = { 0.0f, 0.0f, 6.0f };
    float                                   m_queda = 0.0f;
    float                                   m_giro = 3.14159f;
};

} // namespace jogo
