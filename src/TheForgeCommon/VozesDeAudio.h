#pragma once

// VozesDeAudio — quanto vai para cada ouvido, e que voz cede quando faltam (task 40).
//
// So conta, sem XAudio2: quem toca e o `ForgeAudio.cpp`.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace forgeaudio {

struct Ouvidos
{
    float esquerdo = 0.0f;
    float direito = 0.0f;
};

/// De `volume` (0 a 1) e `lado` (-1 a 1) para o ganho de cada alto-falante.
///
/// - **No meio, os dois tocam por inteiro**, como o XAudio2 faz sozinho com um som mono: um
///   `play(id)` soa como sempre.
/// - **O som nao enfraquece ao ir para o lado:** a energia somada e sempre a mesma. Por isso o
///   ouvido do lado passa de 1.
/// - **O outro ouvido nunca se cala de todo.** De fone, um som num ouvido so parece estar
///   dentro da cabeca.
[[nodiscard]] inline Ouvidos ouvidos(const float volume, const float lado)
{
    constexpr float kAbertura = 0.85f;
    constexpr float kQuartoDeVolta = 0.785398163f; // 45 graus: o meio
    constexpr float kRaizDeDois = 1.41421356f;

    const float v = volume > 0.0f ? std::min(volume, 1.0f) : 0.0f; // o NaN cai no zero
    const float l = lado == lado ? std::clamp(lado, -1.0f, 1.0f) * kAbertura : 0.0f;
    const float angulo = kQuartoDeVolta * (1.0f + l);
    return { v * kRaizDeDois * std::cos(angulo), v * kRaizDeDois * std::sin(angulo) };
}

/// Uma voz do rodizio, para escolher quem cede.
struct Voz
{
    bool     livre = true;
    float    volume = 0.0f;
    uint32_t ordem = 0; ///< quando comecou: a menor e a mais antiga
};

inline constexpr std::size_t kNenhumaVoz = static_cast<std::size_t>(-1);

/// A voz para um som novo: uma livre, ou a que toca mais baixo. No empate, a mais antiga.
/// `kNenhumaVoz` se todas tocam mais alto que ele: entao e ele que nao toca.
[[nodiscard]] inline std::size_t escolherVoz(const Voz* vozes, const std::size_t quantas, const float volume)
{
    std::size_t cede = kNenhumaVoz;
    for (std::size_t i = 0; i < quantas; ++i)
    {
        const Voz& v = vozes[i];
        if (v.livre)
        {
            return i;
        }
        if (v.volume <= volume && (cede == kNenhumaVoz || v.volume < vozes[cede].volume ||
                                   (v.volume == vozes[cede].volume && v.ordem < vozes[cede].ordem)))
        {
            cede = i;
        }
    }
    return cede;
}

} // namespace forgeaudio
