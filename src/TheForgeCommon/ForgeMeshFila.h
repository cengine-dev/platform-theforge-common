#pragma once

// ForgeMeshFila — o que a cena pede e a ordem em que vai a GPU (task 32).
//
// Peca INTERNA: quem desenha inclui so o `ForgeMesh.h`.

#include "ForgeMeshRecursos.h"
#include "ForgeMeshSombra.h"
#include "LotesDeDesenho.h"
#include "LuzAmbiente.h"
#include "RelogioDaPlaca.h"

namespace forgemesh {

namespace detalhe {

/// O lado do mapa em pontos e o tamanho de um ponto no mundo. Zero: este mapa nao vale no quadro.
inline float4 medidasDaSombra(const MapaDeSombra& mapa, const bool vale)
{
    return vale ? float4((float)mapa.lado, texelDaSombra(mapa.area, mapa.lado), 0.0f, 0.0f) : float4(0.0f, 0.0f, 0.0f, 0.0f);
}

/// Escreve camera, luz, ambiente e sombra do quadro. `daLuz`: a camera da luz em cada mapa.
inline void escreverQuadro(const bool (&comSombra)[kMapasDeSombra], const mat4 (&daLuz)[kMapasDeSombra],
                           const VistaDaCamera& vista)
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
    const AmbienteEmReta ambiente = ambienteEmReta(gCeu, gChao);
    quadro.ambiente = float4(ambiente.meio[0], ambiente.meio[1], ambiente.meio[2], 0.0f);
    quadro.ambienteVaria = float4(ambiente.variacao[0], ambiente.variacao[1], ambiente.variacao[2], 0.0f);
    // `x != 0` LIGA a conferencia. O sentido inverteu em relacao ao
    // `albedo.w` da 0.22.1, onde zero ligava -- e esta escrito nos dois
    // lados.
    quadro.modoDeConferencia = float4(gModo.usarMaterial ? 0.0f : 1.0f, 0.0f, 0.0f, 0.0f);

    quadro.luzViewProj = daLuz[kPerto];
    quadro.luzViewProjLonge = daLuz[kLonge];
    quadro.sombra = medidasDaSombra(gMapasDeSombra[kPerto], comSombra[kPerto]);
    quadro.sombraLonge = medidasDaSombra(gMapasDeSombra[kLonge], comSombra[kLonge]);

    gCurrent.luzesDeFora = escolherLuzes(gLuzesPontuais, vista, kMaxLuzesPontuais);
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
    if (comSombra[kLonge])
    {
        quadro.luzViewProj = daLuz[kLonge]; // o vertice da sombra le sempre este campo
        escreverCb(gCbDoQuadro[gDesc.frameCount + gFrameIndex], quadro);
    }
}

/// Desenha os corpos de `gOrdem`, nesta ordem, com os iguais vizinhos num comando so. `comMaterial` falso no
/// passe de sombra, que nao le o conjunto dele. `quadro`: qual dos conjuntos PerFrame.
inline void desenharOrdem(Rampa& rampa, Pipeline* const* pipelines, const bool comMaterial, const uint32_t quadro)
{
    if (gOrdem.empty())
    {
        return;
    }
    const uint32_t comeco = gOrdemUsada;
    uint32_t*      numeros = (uint32_t*)gBufDaOrdem[gFrameIndex]->pCpuMappedAddress + comeco;
    for (const Pedido* p : gOrdem)
    {
        *numeros++ = p->objeto;
    }
    gOrdemUsada += (uint32_t)gOrdem.size();

    const auto iguais = [comMaterial](const Pedido* a, const Pedido* b) { return a->malha == b->malha && (!comMaterial || a->material == b->material); };
    const Pedido* antes = NULL; // o que ja esta ligado nao se liga de novo
    emLotes(gOrdem, rampa, iguais, [&](const std::size_t primeiro, const uint32_t quantos) {
        const Pedido& p = *gOrdem[primeiro];
        Geometry*     g = gMalhas[p.malha];
        forgetrava::placa().objeto(gNomesDeMalha[p.malha], quantos);
        if (antes == NULL || antes->variante != p.variante)
        {
            cmdBindPipeline(gCmd, pipelines[p.variante]);
            cmdBindDescriptorSet(gCmd, quadro, gConjuntoDoQuadro);
            antes = NULL;
        }
        // Trocar o material de um objeto e trocar este indice -- **a geometria nao
        // volta a passar**, que e o criterio 4 da task 12.
        if (comMaterial && (antes == NULL || antes->material != p.material))
        {
            cmdBindDescriptorSet(gCmd, p.material, gConjuntoDeMaterial);
        }
        if (antes == NULL || antes->malha != p.malha)
        {
            Buffer*        buffers[] = { g->pVertexBuffers[0], gBufDaOrdem[gFrameIndex] };
            const uint32_t passos[] = { g->mVertexStrides[0], (uint32_t)sizeof(uint32_t) };
            cmdBindVertexBuffer(gCmd, 2, buffers, passos, NULL);
            cmdBindIndexBuffer(gCmd, g->pIndexBuffer, g->mIndexType, 0);
        }
        cmdDrawIndexedInstanced(gCmd, g->mIndexCount, 0, quantos, 0, comeco + (uint32_t)primeiro);
        antes = &p;
        ++gCurrent.comandos;
    });
}

/// Vai para a placa? So o que esta fora da vista, por inteiro, nao vai (task 49).
[[nodiscard]] inline bool aparece(const Pedido& p, const cengine::math3d::Frustum& vista)
{
    return !gModo.descartar || touches(vista, p.tamanho);
}

/// Poe em `gOrdem` os que fazem sombra neste mapa, da malha mais leve para a mais pesada. So a profundidade se
/// grava, entao a imagem e a mesma em qualquer ordem. Existe por medicao (task 50): a placa do dono travava
/// quando o quadro comecava pelos pesados.
inline void ordenarSombra(const cengine::math3d::Frustum& daLuz)
{
    gOrdem.clear();
    for (const Pedido& p : gOpacosDoQuadro)
    {
        if (aparece(p, daLuz))
        {
            gOrdem.push_back(&p);
        }
    }
    std::stable_sort(gOrdem.begin(), gOrdem.end(), [](const Pedido* a, const Pedido* b) {
        const uint32_t pesoA = gMalhas[a->malha]->mIndexCount;
        const uint32_t pesoB = gMalhas[b->malha]->mIndexCount;
        return pesoA != pesoB ? pesoA < pesoB : a->malha < b->malha;
    });
}

/// Poe em `gOrdem` os opacos, com os iguais lado a lado, e cada grupo do mais perto para o mais longe: o que
/// fica atras de outro ja nao se pinta. A imagem nao depende disto, porque a profundidade resolve quem fica na frente.
inline void ordenarOpacos()
{
    gOrdem.clear();
    for (const Pedido& p : gOpacosDoQuadro)
    {
        gOrdem.push_back(&p);
    }
    std::stable_sort(gOrdem.begin(), gOrdem.end(), [](const Pedido* a, const Pedido* b) {
        return std::tie(a->variante, a->malha, a->material, a->longe) < std::tie(b->variante, b->malha, b->material, b->longe);
    });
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

    cengine::math3d::Mat4 daCamera;
    paraColunaMaior(gViewProj, daCamera.m);
    const VistaDaCamera vista{ daCamera };

    // Quem faz sombra se escolhe pela LUZ: o que esta atras de quem olha pode fazer sombra a frente.
    cengine::math3d::Frustum daLuzPraFrente[kMapasDeSombra] = {};
    bool comSombra[kMapasDeSombra] = {};
    mat4 daLuz[kMapasDeSombra] = { mat4::identity(), mat4::identity() };
    for (uint32_t i = 0; i < kMapasDeSombra; ++i)
    {
        const MapaDeSombra& mapa = gMapasDeSombra[i];
        cengine::math3d::Mat4 m;
        comSombra[i] = mapa.alvo != NULL && !gOpacosDoQuadro.empty() && matrizDaSombra(gLuz.direction, mapa.area, mapa.lado, m.m);
        daLuz[i] = comSombra[i] ? deColunaMaior(m.m) : mat4::identity();
        daLuzPraFrente[i] = openTowardViewer(frustumOf(m));
    }
    escreverQuadro(comSombra, daLuz, vista);

    gCurrent.sombras = 0;
    forgetempo::placa().comecar(gCmd, forgetempo::Trecho::Sombra);
    gOrdemUsada = 0;
    Rampa rampa;
    for (uint32_t i = 0; i < kMapasDeSombra; ++i)
    {
        if (!comSombra[i])
        {
            continue;
        }
        forgetrava::placa().trecho(i == kPerto ? "sombra" : "sombra de longe");
        abrirMapaDeSombra(gMapasDeSombra[i]);
        ordenarSombra(daLuzPraFrente[i]);
        desenharOrdem(rampa, gPipelinesDeSombra, false, i * gDesc.frameCount + gFrameIndex);
        gCurrent.sombras += (uint32_t)gOrdem.size();
    }
    fecharMapasDeSombra();
    forgetempo::placa().acabar(gCmd, forgetempo::Trecho::Sombra);
    forgetempo::placa().comecar(gCmd, forgetempo::Trecho::Corpos);

    // Os mapas de sombra ja usaram a lista inteira; daqui em diante so o que se ve.
    const auto escondido = [&vista](const Pedido& p) { return !aparece(p, vista.planos); };
    gCurrent.foraDaVista = (uint32_t)(std::erase_if(gOpacosDoQuadro, escondido) + std::erase_if(gTransparentesDoQuadro, escondido));

    const vec4                  linha = gViewProj.getRow(2);
    const cengine::math3d::Vec3 fundo = { linha.getX(), linha.getY(), linha.getZ() };
    for (std::vector<Pedido>* fila : { &gOpacosDoQuadro, &gTransparentesDoQuadro })
    {
        for (Pedido& p : *fila)
        {
            p.longe = dot(fundo, p.origem);
        }
    }

    forgetrava::placa().trecho("opacos");
    ordenarOpacos();
    desenharOrdem(rampa, gPipelines, true, gFrameIndex);

    std::stable_sort(gTransparentesDoQuadro.begin(), gTransparentesDoQuadro.end(),
                     [](const Pedido& a, const Pedido& b) { return a.longe > b.longe; });
    forgetrava::placa().trecho("transparentes");
    gOrdem.clear();
    for (const Pedido& p : gTransparentesDoQuadro)
    {
        gOrdem.push_back(&p);
    }
    desenharOrdem(rampa, gTransparentes, true, gFrameIndex);

    forgetrava::placa().trecho("particulas");
    forgebillboard::desenharFila(gCmd, gFrameIndex, gViewProj, gConjuntoDoQuadro);
    forgetempo::placa().acabar(gCmd, forgetempo::Trecho::Corpos);
    forgetrava::placa().trecho("textos e linhas");
}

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
    cengine::math3d::Sphere tamanho = detalhe::gEsferasDeMalha[vaga].repouso;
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
        // A memoria de `destino` e da placa, e le-la de volta e lento: a conta do tamanho usa esta copia.
        static std::vector<cengine::math3d::Mat4> poses;
        poses.resize(skin->mJointCount);
        for (uint32_t i = 0; i < skin->mJointCount; ++i)
        {
            // O indice que o vertice guarda e da MALHA; o `pJointRemaps` leva ao
            // do esqueleto, que tem juntas a mais (a armadura e a 0).
            const uint32_t junta = skin->pJointRemaps[i];
            const mat4 naPose = (juntas && junta < quantasJuntas) ? juntas[junta] * skin->pInverseBindPoses[i] : mat4::identity();
            destino[i] = naPose;
            paraColunaMaior(naPose, poses[i].m);
        }
        tamanho = detalhe::gEsferasDeMalha[vaga].naPose({ poses.data(), skin->mJointCount });
        detalhe::gJuntasUsadas += skin->mJointCount;
        detalhe::gCurrent.juntas = detalhe::gJuntasUsadas;
    }

    // ---- o objeto ----
    const uint32_t numero = detalhe::gUsadas++;
    cengine::math3d::Mat4 mundo;
    paraColunaMaior(model, mundo.m);
    DadosDoObjeto objeto = {};
    static_assert(offsetof(DadosDoObjeto, juntas) == sizeof(mundo), "as quatro colunas vem antes das juntas");
    memcpy(&objeto, mundo.m, sizeof(mundo));
    objeto.juntas = uint4(primeiraJunta, 0u, 0u, 0u);
    memcpy((DadosDoObjeto*)detalhe::gBufDeObjetos[detalhe::gFrameIndex]->pCpuMappedAddress + numero, &objeto, sizeof(objeto));

    // ---- o material ----
    //
    // O FATOR e escrito no `loadMaterial`, e nao aqui: ele muda quando o
    // material muda, e nao quando um corpo e desenhado. Era essa a mistura de
    // cadencias que a task 18 desfez.
    const uint32_t slotDoMaterial = temMaterial ? (TabelaDeRecursos::vagaDe(material) + 1u) : 0u;

    detalhe::Pedido pedido = {};
    pedido.malha = vaga;
    pedido.objeto = numero;
    pedido.material = slotDoMaterial;
    pedido.variante = variante;
    const vec3 origem = model.getTranslation();
    pedido.origem = { origem.getX(), origem.getY(), origem.getZ() };
    pedido.tamanho = transformed(mundo, tamanho);
    const bool transparente = temMaterial && detalhe::gMaterialTransparente[TabelaDeRecursos::vagaDe(material)];
    (transparente ? detalhe::gTransparentesDoQuadro : detalhe::gOpacosDoQuadro).push_back(pedido);

    ++detalhe::gCurrent.draws;
}

} // namespace detalhe

} // namespace forgemesh
