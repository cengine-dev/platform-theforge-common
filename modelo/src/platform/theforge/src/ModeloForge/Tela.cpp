#include "Tela.h"

#include "ForgeFrame.h"
#include "ForgeMesh.h"
#include "ForgeUi.h"

#include <cengine/camera3d/Camera.hpp>
#include <cengine/math3d/Transform.hpp>

#include <string>

#include "Common_3/Utilities/Interfaces/IMemory.h" // deve ser o ultimo include

namespace jogo {
namespace {

using namespace cengine::math3d;
using cengine::input::Key;

} // namespace

void Tela::onEnter()
{
    if (m_carregou)
    {
        return;
    }
    m_carregou = true;
    m_cubo = m_recursos.loadMesh("cubo.bin");       // de lado 1, com o meio na origem
    m_capsula = m_recursos.loadMesh("capsula.bin"); // 1,8 m de altura e 0,4 m de raio, com os pes na origem
    m_chao = m_recursos.loadColor(0.16f, 0.17f, 0.20f);
    m_parede = m_recursos.loadColor(0.24f, 0.21f, 0.18f);
    m_area = m_recursos.loadColor(0.08f, 0.40f, 0.14f);
    m_caixa = m_recursos.loadColor(0.60f, 0.38f, 0.17f);
    m_jogador = m_recursos.loadColor(0.10f, 0.35f, 0.75f);
}

void Tela::input()
{
    const cengine::input::KeyEvent evento = m_teclado.readKey(); // uma tecla por quadro
    if (evento.key == Key::Escape)
    {
        m_sair = true;
    }
    if (evento.character == 'r' || evento.character == 'R')
    {
        m_mundo = Mundo{};
    }
}

void Tela::update(const cengine::core::Seconds dt)
{
    // A camera olha para -Z: a seta para cima anda para la.
    const Vec3 direcao = { m_teclado.heldAxis(Key::Left, Key::Right), 0.0f, m_teclado.heldAxis(Key::Up, Key::Down) };
    m_mundo.avancar(direcao, static_cast<float>(dt.count()));
}

void Tela::render()
{
    // 1. Camera, luz e sombra, antes do primeiro `draw`.
    const forgeframe::Target& alvo = forgeframe::target();
    const Mat4 vista = cengine::camera3d::view(cengine::camera3d::Orbit{ .target = {}, .distance = 20.0f, .pitch = 0.9f });
    const Mat4 projecao = cengine::camera3d::perspective(0.8f, static_cast<float>(alvo.width) / static_cast<float>(alvo.height), 0.1f, 100.0f);
    forgemesh::setCamera(multiply(projecao, vista)); // a da direita se aplica primeiro
    forgemesh::setLight({ .direction = { -0.4f, -1.0f, -0.6f }, .intensity = 2.5f });
    forgemesh::setAmbient({ .color = { 0.25f, 0.27f, 0.32f } });
    forgemesh::setShadow({ {}, 14.0f });

    // 2. Os corpos.
    const auto bloco = [this](const cengine::collision3d::Aabb& b, const forgemesh::MaterialHandle material) {
        forgemesh::draw(m_cubo, matrix({ .position = (b.min + b.max) * 0.5f, .scale = b.max - b.min }), material);
    };
    for (const auto& b: m_mundo.lugar())
    {
        bloco(b, &b == &m_mundo.lugar().front() ? m_chao : m_parede);
    }
    const auto& area = m_mundo.area();
    bloco({ area.min, { area.max.x, 0.02f, area.max.z } }, m_area);
    for (const auto id: m_mundo.corpos().bodies())
    {
        const auto& c = m_mundo.corpos().body(id);
        forgemesh::draw(m_cubo, matrix({ .position = c.position, .rotation = c.rotation, .scale = c.shape.half * 2.0f }), m_caixa);
    }
    forgemesh::draw(m_capsula, matrix({ .position = m_mundo.jogador(), .rotation = fromAxisAngle({ 0.0f, 1.0f, 0.0f }, m_mundo.giro()) }), m_jogador);

    // 3. O texto, por cima.
    forgeui::drawText("Leve as caixas para a area verde: " + std::to_string(m_mundo.entregues()) + " de 3", 24.0f, 24.0f, 22.0f, forgeui::color::kTitle);
    forgeui::drawText("SETAS: andar e empurrar    R: de novo    ESC: sair", 24.0f, 54.0f, 16.0f, forgeui::color::kDim);
    if (m_mundo.venceu())
    {
        forgeui::drawTextCentered("PRONTO!", forgeui::screenHeight() * 0.4f, 56.0f, forgeui::color::kSuccess);
    }
}

} // namespace jogo
