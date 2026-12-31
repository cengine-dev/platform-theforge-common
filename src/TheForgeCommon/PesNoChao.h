#pragma once

// Os pes de um ator no chao torto (task 53, EXPERIMENTAL): le as pernas que a animacao deixou, pergunta ao
// `cengine::collision3d::Feet` onde cada pe vai, e dobra as pernas ate la.
//
//     forgeanim::update(ator, dt);
//     const auto pose = forgeanim::plantFeet(ator, pernas, m_pes, corpo, solidos, dt); // o `m_pes` e deste corpo
//     corpo.position.y += pose.drop;                                                   // e so entao desenhe
//
// Fica fora do `ForgeAnimation.h` porque pede o `collision3d`, que nem todo jogo liga.

#include <cengine/collision3d/Feet.hpp>
#include <cengine/math3d/Transform.hpp>

#include "ForgeAnimation.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>

namespace forgeanim {

/// `body` e onde o corpo se desenha antes de descer: posicao e giro em pe. A escala tem de ser 1: um corpo maior ja
/// vem maior no modelo, e usa o `scaled` nas medidas. Ele olha para o +Z do modelo, e o joelho dobra para la.
///
/// `standing` falso: no ar, ou caido. Membro que nao foi achado no esqueleto fica como a animacao o deixou.
inline cengine::collision3d::Feet::Pose plantFeet(const ActorHandle h, const std::span<const Limb> legs, cengine::collision3d::Feet& feet,
                                                  const cengine::math3d::Transform& body, const cengine::collision3d::Solids& solids, const float dt,
                                                  const cengine::collision3d::FeetSettings& settings = {}, const bool standing = true)
{
    using namespace cengine::collision3d;
    using cengine::math3d::rotate;
    using Giro = cengine::math3d::Quat;
    constexpr cengine::math3d::Vec3 kAFrente = { 0.0f, 0.0f, 1.0f };

    const std::size_t             quantas = std::min(legs.size(), Feet::kMost);
    std::array<Leg, Feet::kMost> pernas = {};
    for (std::size_t i = 0; i < quantas; ++i)
    {
        const auto raiz = jointPosition(h, legs[i].root), dobra = jointPosition(h, legs[i].mid), ponta = jointPosition(h, legs[i].end);
        pernas[i] = { body.position + rotate(body.rotation, raiz), body.position + rotate(body.rotation, ponta),
                      cengine::math3d::length(dobra - raiz) + cengine::math3d::length(ponta - dobra) };
    }
    const Feet::Pose pose = feet.plant(std::span(pernas).first(quantas), rotate(body.rotation, kAFrente), body.position.y, solids, dt, settings, standing);

    const Giro volta = { -body.rotation.x, -body.rotation.y, -body.rotation.z, body.rotation.w };
    const auto baixo = body.position + cengine::math3d::Vec3{ 0.0f, pose.drop, 0.0f };
    for (std::size_t i = 0; i < quantas; ++i)
    {
        bendLimb(h, legs[i], rotate(volta, pose.feet[i].ankle - baixo), kAFrente);
        rotateJoint(h, legs[i].end, volta * pose.feet[i].tilt * body.rotation);
    }
    return pose;
}

} // namespace forgeanim
