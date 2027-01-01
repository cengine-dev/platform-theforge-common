// Onde tudo se junta: abre o The-Forge, liga o que o jogo usa do casco, e entrega o laco a cengine.

#include <cengine/core/EngineManager.hpp>

#include "platform/theforge/src/__NOME__/Tela.h"

#include "ForgeSubsistemas.h"
#include "ForgeUi.h"
#include "TheForgeWindowManager.h"

#include <cstdlib>
#include <memory>

int main()
{
    const SubsistemasDoForge forge{ "__NOME__" }; // antes de tudo: fecha por ultimo
    if (!forge.abriu())
    {
        return EXIT_FAILURE;
    }

    TheForgeWindowDesc desc = {};
    desc.appName = "__TITULO__";
    desc.depth.enabled = true;
    desc.mesh.enabled = true;
    // O que nao couber sai branco ou nao aparece, e so o log diz.
    desc.mesh.maxMeshes = 16;
    desc.mesh.maxMaterials = 32;
    desc.mesh.shadowMapSize = 2048;
    desc.registroDaTrava = true; // se a placa de video parar, o log diz em que desenho

    auto engine = cengine::core::EngineManager::owned(std::make_unique<TheForgeWindowManager>(desc),
                                                      std::make_unique<jogo::Tela>(forgeui::keyboard()));
    engine.start();
    return EXIT_SUCCESS;
}
