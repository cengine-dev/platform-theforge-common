#pragma once

// ForgeMeshFila — o que a cena pede e a ordem em que vai a GPU (task 32).
//
// Peca INTERNA: quem desenha inclui so o `ForgeMesh.h`.

#include "ForgeMeshRecursos.h"
#include "ForgeMeshSombra.h"

namespace forgemesh {

namespace detalhe {

/// Escreve camera, luz, ambiente e sombra do quadro.
inline void escreverQuadro(const bool comSombra, const mat4& daLuz)
{
    UniformeDoQuadro quadro = {};
    quadro.viewProj = gViewProj;

    // **A negacao acontece aqui**, uma vez por QUADRO agora: o desc guarda
    // "para onde a luz viaja" (convencao do Blender) e o shader quer "de
    // onde ela vem", que e o sinal que o `dot(N, L)` espera.
    //
    // `float4` e nao `vec4`: o `DATA(float4, ...)` do FSL expande, no lado
    // C++, para o `float4` POD do ModifiedSonyMath -- so `float4x4` e
    // remapeado (para `mat4`, `fsl_srt.h:34`). Os dois existem e nao se
    // convertem.
    const vec3  viaja = vec3(gLuz.direction.x, gLuz.direction.y, gLuz.direction.z);
    const float comprimento = length(viaja);
    const vec3  vem = (comprimento > 1e-6f) ? (-viaja / comprimento) : vec3(0.0f, 1.0f, 0.0f);

    quadro.luzDirecao = float4(vem.getX(), vem.getY(), vem.getZ(), 0.0f); // w nao usado
    quadro.luzCor =
        float4(gLuz.color[0], gLuz.color[1], gLuz.color[2], gLuz.intensity);
    quadro.ambiente = float4(gAmbiente.color[0], gAmbiente.color[1],
                             gAmbiente.color[2], gAmbiente.intensity);
    // `x != 0` LIGA a conferencia. O sentido inverteu em relacao ao
    // `albedo.w` da 0.22.1, onde zero ligava -- e esta escrito nos dois
    // lados.
    quadro.modoDeConferencia = float4(gModo.usarMaterial ? 0.0f : 1.0f, 0.0f, 0.0f, 0.0f);

    if (comSombra)
    {
        quadro.luzViewProj = daLuz;
        quadro.sombra = float4((float)gDesc.shadowMapSize, texelDaSombra(gAreaDeSombra, gDesc.shadowMapSize), 0.0f, 0.0f);
    }

    float linhas[4][4] = {};
    for (int i = 0; i < 4; ++i)
    {
        const vec4 linha = gViewProj.getRow(i);
        linhas[i][0] = linha.getX();
        linhas[i][1] = linha.getY();
        linhas[i][2] = linha.getZ();
        linhas[i][3] = linha.getW();
    }
    gCurrent.luzesDeFora = escolherLuzes(gLuzesPontuais, linhas, kMaxLuzesPontuais);
    gCurrent.luzes = (uint32_t)gLuzesPontuais.size();
    quadro.quantasLuzes = float4((float)gLuzesPontuais.size(), 0.0f, 0.0f, 0.0f);
    for (std::size_t i = 0; i < gLuzesPontuais.size(); ++i)
    {
        const PointLight& l = gLuzesPontuais[i];
        quadro.luzPosicao[i] = float4(l.position.x, l.position.y, l.position.z, l.range);
        quadro.luzPontualCor[i] =
            float4(l.color[0] * l.intensity, l.color[1] * l.intensity, l.color[2] * l.intensity, 0.0f);
    }

    escreverCb(gCbDoQuadro[gFrameIndex], quadro);
}

/// Um desenho. `comMaterial` falso no passe de sombra, que nao le o conjunto dele.
inline void executar(const Pedido& p, Pipeline* const* pipelines, const bool comMaterial)
{
    Geometry* g = gMalhas[p.malha];
    cmdBindPipeline(gCmd, pipelines[p.variante]);
    cmdBindDescriptorSet(gCmd, gFrameIndex, gConjuntoDoQuadro);
    // Trocar o material de um objeto e trocar este indice -- **a geometria nao
    // volta a passar**, que e o criterio 4 da task 12.
    if (comMaterial)
    {
        cmdBindDescriptorSet(gCmd, p.material, gConjuntoDeMaterial);
    }
    cmdBindDescriptorSet(gCmd, p.objeto, gConjuntoDoObjeto);
    cmdBindVertexBuffer(gCmd, 1, &g->pVertexBuffers[0], g->mVertexStrides, NULL);
    cmdBindIndexBuffer(gCmd, g->pIndexBuffer, g->mIndexType, 0);
    cmdDrawIndexed(gCmd, g->mIndexCount, 0, 0);
}

/// Desenha o que a cena pediu, na ordem que a imagem exige: o mapa de sombra, os
/// opacos, os transparentes do mais longe para o mais perto, e os billboards.
///
/// Roda uma vez por quadro: quando a primeira ponte 2D abre o overlay ou, se
/// nenhuma abrir, no `end()`.
inline void executarFila()
{
    if (gCmd == NULL || gFilaExecutada)
    {
        return;
    }
    gFilaExecutada = true;

    float      m[16] = {};
    const bool comSombra = gMapaDeSombraRT != NULL && !gOpacosDoQuadro.empty() &&
                           matrizDaSombra(gLuz.direction, gAreaDeSombra, gDesc.shadowMapSize, m);
    escreverQuadro(comSombra, comSombra ? deColunaMaior(m) : mat4::identity());

    if (comSombra)
    {
        cmdBindRenderTargets(gCmd, NULL);
        levarMapaPara(RESOURCE_STATE_DEPTH_WRITE);

        BindRenderTargetsDesc alvo = {};
        alvo.mDepthStencil = { gMapaDeSombraRT, LOAD_ACTION_CLEAR };
        cmdBindRenderTargets(gCmd, &alvo);
        cmdSetViewport(gCmd, 0.0f, 0.0f, (float)gDesc.shadowMapSize, (float)gDesc.shadowMapSize, 0.0f, 1.0f);
        cmdSetScissor(gCmd, 0, 0, gDesc.shadowMapSize, gDesc.shadowMapSize);
        for (const Pedido& p : gOpacosDoQuadro)
        {
            executar(p, gPipelinesDeSombra, false);
        }
        gCurrent.sombras = (uint32_t)gOpacosDoQuadro.size();

        cmdBindRenderTargets(gCmd, NULL);
    }
    if (gEstadoDoMapa != RESOURCE_STATE_SHADER_RESOURCE && gMapaDeSombraRT != NULL)
    {
        // Tambem no primeiro quadro SEM sombra: o mapa fica ligado ao material.
        levarMapaPara(RESOURCE_STATE_SHADER_RESOURCE);
        forgeframe::returnToScene();
    }

    for (const Pedido& p : gOpacosDoQuadro)
    {
        executar(p, gPipelines, true);
    }

    const vec4  linha = gViewProj.getRow(2);
    const cengine::math3d::Vec3 fundo = { linha.getX(), linha.getY(), linha.getZ() };
    const auto  distancia = [&fundo](const Pedido& p) { return dot(fundo, p.origem); };
    std::stable_sort(gTransparentesDoQuadro.begin(), gTransparentesDoQuadro.end(),
                     [&distancia](const Pedido& a, const Pedido& b)
                     { return distancia(a) > distancia(b); });
    for (const Pedido& p : gTransparentesDoQuadro)
    {
        executar(p, gTransparentes, true);
    }

    forgebillboard::desenharFila(gCmd, gFrameIndex, gViewProj, gConjuntoDoQuadro);
}

} // namespace detalhe

namespace detalhe {

/// O caminho unico dos dois desenhos. `juntas` NULL = pose de repouso.
inline void desenhar(const Handle h, const mat4& model, const MaterialHandle material, const mat4* juntas,
                     const uint32_t quantasJuntas)
{
    if (!detalhe::gEnabled || detalhe::gCmd == NULL || detalhe::gPipelines[kSimples] == NULL)
    {
        return;
    }
    if (detalhe::gFilaExecutada)
    {
        if (!detalhe::gForaDaCenaLogado)
        {
            LOGF(eWARNING, "[forgemesh] draw depois do texto, sprite ou linha: a cena 3D ja fechou. Desenhe a malha antes");
            detalhe::gForaDaCenaLogado = true;
        }
        ++detalhe::gCurrent.dropped;
        return;
    }
    if (!detalhe::gVagasDeMalha.vale(h))
    {
        // **Nao e no-op: e um corpo que sumiu.** O caminho normal para chegar
        // aqui e um `loadMesh` que falhou e devolveu `kSemMalha` -- e a cena
        // segue desenhando o quadro inteiro sem ele. Este modulo prega em tres
        // comentarios que falhar calado e o pior jeito de errar; este era um
        // `return;` seco.
        //
        // O log e uma vez por execucao (a cena chama isto 60 vezes por segundo);
        // o `dropped` e o numero, e ele e o mesmo contador do lote cheio,
        // porque a pergunta que o consumidor faz e uma so: *sumiu alguma coisa?*
        if (!detalhe::gHandleInvalidoLogado)
        {
            LOGF(eWARNING, "[forgemesh] draw com malha invalida (0x%x) - o loadMesh falhou, ou ela ja foi liberada?", h);
            detalhe::gHandleInvalidoLogado = true;
        }
        ++detalhe::gCurrent.dropped;
        return;
    }
    const bool temMaterial = detalhe::gVagasDeMaterial.vale(material);
    if (material != kSemMaterial && !temMaterial)
    {
        // Material invalido NAO dropa o desenho: o corpo aparece com o material
        // padrao, que e uma imagem util. Mas ele tem de se distinguir de
        // `kSemMaterial` ("nao pedi"), senao um `loadMaterial` que falhou vira
        // uma cor levemente diferente e mais nada.
        if (!detalhe::gMaterialInvalidoLogado)
        {
            LOGF(eWARNING, "[forgemesh] draw com material invalido (0x%x) - fica o padrao", material);
            detalhe::gMaterialInvalidoLogado = true;
        }
    }
    if (detalhe::gUsadas >= detalhe::gDesc.maxInstances)
    {
        if (!detalhe::gOverflowLogged)
        {
            LOGF(eWARNING, "[forgemesh] lote cheio (%u instancias) - malha dropada", detalhe::gDesc.maxInstances);
            detalhe::gOverflowLogged = true;
        }
        ++detalhe::gCurrent.dropped;
        return;
    }

    // ---- as juntas (task 14) ----
    //
    // Antes de gastar a instancia: um corpo que nao coube nao ocupa lugar.
    const uint32_t      vaga = TabelaDeRecursos::vagaDe(h);
    const GeometryData* skin = detalhe::gDadosDeSkin[vaga];
    const Variante      variante = skin ? kComEsqueleto : kSimples;
    const uint32_t      primeiraJunta = detalhe::gJuntasUsadas;
    if (skin)
    {
        if (primeiraJunta + skin->mJointCount > detalhe::gDesc.maxJuntas)
        {
            if (!detalhe::gJuntasEstouradasLogado)
            {
                LOGF(eWARNING, "[forgemesh] maxJuntas (%u) estourado - corpo animado dropado",
                     detalhe::gDesc.maxJuntas);
                detalhe::gJuntasEstouradasLogado = true;
            }
            ++detalhe::gCurrent.dropped;
            return;
        }

        mat4* destino = (mat4*)detalhe::gBufDeJuntas[detalhe::gFrameIndex]->pCpuMappedAddress + primeiraJunta;
        for (uint32_t i = 0; i < skin->mJointCount; ++i)
        {
            // O indice que o vertice guarda e da MALHA; o `pJointRemaps` leva ao
            // do esqueleto, que tem juntas a mais (a armadura e a 0).
            const uint32_t junta = skin->pJointRemaps[i];
            destino[i] = (juntas && junta < quantasJuntas) ? juntas[junta] * skin->pInverseBindPoses[i]
                                                           : mat4::identity();
        }
        detalhe::gJuntasUsadas += skin->mJointCount;
        detalhe::gCurrent.juntas = detalhe::gJuntasUsadas;
    }

    const uint32_t trecho = detalhe::gFrameIndex * detalhe::gDesc.maxInstances + detalhe::gUsadas;
    uint8_t* const destinoDoObjeto = (uint8_t*)detalhe::gCbDoObjeto[detalhe::gFrameIndex]->pCpuMappedAddress +
                                     (std::size_t)detalhe::gUsadas * detalhe::gPassoDoObjeto;
    ++detalhe::gUsadas;

    // ---- o objeto ----
    UniformeDoObjeto objeto = {};
    objeto.modelo = model;
    objeto.juntas = uint4(primeiraJunta, 0u, 0u, 0u);
    memcpy(destinoDoObjeto, &objeto, sizeof(objeto));

    // ---- o material ----
    //
    // O FATOR e escrito no `loadMaterial`, e nao aqui: ele muda quando o
    // material muda, e nao quando um corpo e desenhado. Era essa a mistura de
    // cadencias que a task 18 desfez.
    const uint32_t slotDoMaterial = temMaterial ? (TabelaDeRecursos::vagaDe(material) + 1u) : 0u;

    detalhe::Pedido pedido = {};
    pedido.malha = vaga;
    pedido.objeto = trecho;
    pedido.material = slotDoMaterial;
    pedido.variante = variante;
    const vec3 origem = model.getTranslation();
    pedido.origem = { origem.getX(), origem.getY(), origem.getZ() };
    const bool transparente = temMaterial && detalhe::gMaterialTransparente[TabelaDeRecursos::vagaDe(material)];
    (transparente ? detalhe::gTransparentesDoQuadro : detalhe::gOpacosDoQuadro).push_back(pedido);

    ++detalhe::gCurrent.draws;
}

} // namespace detalhe

} // namespace forgemesh
