#pragma once

// ForgeAnimation — esqueletos, clipes e ATORES (task 14, itens 1 e 2).
//
//   rig    um `skeleton.ozz`    compartilhado
//   clipe  um `<acao>.ozz`      compartilhado
//   ator   quem esta tocando    um por personagem: o tempo e a pose sao dele
//
// Dez inimigos sao dez atores, um rig e os mesmos clipes.
//
//     const auto rig   = forgeanim::loadRig("heroi/skeleton.ozz");
//     const forgeanim::ClipHandle clipes[] = {
//         forgeanim::loadClip("heroi/parado.ozz"), forgeanim::loadClip("heroi/andar.ozz") };
//     const auto ator  = forgeanim::createActor(rig, clipes, 2);
//
//     forgeanim::play(ator, 1, 0.2f);               // a faixa 1, em 0,2 s
//     forgeanim::update(ator, dt);                  // uma vez por quadro
//     forgemesh::drawSkinned(malha, modelo, forgeanim::jointMatrices(ator),
//                            forgeanim::jointCount(ator), material);
//
// A amostragem, a mistura e a hierarquia sao do The-Forge (ozz). O que este
// modulo acrescenta e o ciclo de vida, a transicao e as falhas que falam: o
// `Clip::Initialize` devolve `void`, e um clipe ausente viraria um corpo parado.
//
// O consumidor precisa de `TheForgeCommonSkeleton` no `.vcxproj` (libs do ozz).

#include <cstdint>

#include "Common_3/Resources/AnimationSystem/Animation/AnimatedObject.h"
#include "Common_3/Resources/AnimationSystem/Animation/Animation.h"
#include "Common_3/Resources/AnimationSystem/Animation/Clip.h"
#include "Common_3/Resources/AnimationSystem/Animation/ClipController.h"
#include "Common_3/Resources/AnimationSystem/Animation/Rig.h"
#include "Common_3/Utilities/Interfaces/ILog.h"
#include "Common_3/Utilities/Math/MathTypes.h"

#include "TabelaDeRecursos.h"
#include "TransicaoDeClipes.h"

namespace forgeanim {

static_assert(kMaxFaixas == MAX_NUM_CLIPS, "o teto de clipes do The-Forge mudou");

using RigHandle = uint32_t;
using ClipHandle = uint32_t;
/// Da `TabelaDeRecursos`: o handle de um ator destruido nao passa a apontar para o
/// ator que ocupou o lugar dele.
using ActorHandle = uint32_t;
inline constexpr uint32_t kInvalido = 0xffffffffu;

inline constexpr uint32_t kMaxRigs = 8;
inline constexpr uint32_t kMaxClipes = 64;
inline constexpr uint32_t kMaxAtores = 64;

namespace detalhe {

struct Ator
{
    uint32_t          faixas = 0; // zero = vaga livre
    bool              falhaLogada = false;
    AnimatedObject    objeto;
    Animation         animacao;
    ClipController    controles[kMaxFaixas];
    TransicaoDeClipes transicao;
};

inline Rig      gRigs[kMaxRigs];
inline uint32_t gRigCount = 0;
inline Clip     gClipes[kMaxClipes];
inline uint32_t gClipeCount = 0;
inline Ator     gAtores[kMaxAtores];
inline TabelaDeRecursos gVagasDeAtor{ kMaxAtores };

/// O esqueleto carregado, para o `forgeskeleton`. NULL para handle invalido.
inline Rig* rig(const RigHandle h) { return h < gRigCount ? &gRigs[h] : NULL; }

inline Ator* ator(const ActorHandle h)
{
    return gVagasDeAtor.vale(h) ? &gAtores[TabelaDeRecursos::vagaDe(h)] : NULL;
}

inline void aplicarPesos(Ator& a)
{
    for (uint32_t i = 0; i < a.faixas; ++i)
    {
        a.controles[i].mWeight = a.transicao.peso(i);
    }
}

inline bool amostrar(Ator& a, const float dt)
{
    aplicarPesos(a);
    if (a.objeto.Update(dt))
    {
        return true;
    }
    if (!a.falhaLogada)
    {
        LOGF(eERROR, "[forgeanim] a amostragem falhou - o clipe e deste esqueleto?");
        a.falhaLogada = true;
    }
    return false;
}

inline void soltar(Ator& a)
{
    // O `Animation::Exit` nao zera os campos dele, e o `Initialize` seguinte
    // herdaria a duracao do ator anterior. Dai o objeto novo.
    a.animacao.Exit();
    a.animacao = Animation();
    a.objeto.Exit();
    a.faixas = 0;
}

} // namespace detalhe

/// Carrega um `skeleton.ozz`, relativo ao `RD_ANIMATIONS`.
[[nodiscard]] inline RigHandle loadRig(const char* arquivo)
{
    if (detalhe::gRigCount >= kMaxRigs)
    {
        LOGF(eERROR, "[forgeanim] limite de %u esqueletos carregando '%s'", kMaxRigs, arquivo);
        return kInvalido;
    }
    Rig& rig = detalhe::gRigs[detalhe::gRigCount];
    rig.Initialize(RD_ANIMATIONS, arquivo);
    if (rig.mNumJoints == 0)
    {
        LOGF(eERROR, "[forgeanim] esqueleto '%s' nao carregou", arquivo);
        return kInvalido;
    }
    LOGF(eINFO, "[forgeanim] esqueleto '%s': %u juntas", arquivo, rig.mNumJoints);
    return detalhe::gRigCount++;
}

/// O indice da junta com este nome (o do osso no Blender), para ler em
/// `jointMatrices`: e como se acha a mao (task 28). Percorre os nomes: chamar uma vez, ao carregar.
///
/// `kInvalido` quando nao ha, com log. **Conferir antes de usar como indice.**
[[nodiscard]] inline uint32_t findJoint(const RigHandle rig, const char* nome)
{
    const int32_t junta = rig < detalhe::gRigCount ? detalhe::gRigs[rig].FindJoint(nome) : -1;
    if (junta < 0)
    {
        LOGF(eERROR, "[forgeanim] o esqueleto nao tem a junta '%s'", nome);
        return kInvalido;
    }
    return (uint32_t)junta;
}

/// Carrega um clipe, relativo ao `RD_ANIMATIONS`.
[[nodiscard]] inline ClipHandle loadClip(const char* arquivo)
{
    if (detalhe::gClipeCount >= kMaxClipes)
    {
        LOGF(eERROR, "[forgeanim] limite de %u clipes carregando '%s'", kMaxClipes, arquivo);
        return kInvalido;
    }
    Clip& clipe = detalhe::gClipes[detalhe::gClipeCount];
    clipe.Initialize(RD_ANIMATIONS, arquivo, NULL);
    if (!(clipe.GetDuration() > 0.0f))
    {
        LOGF(eERROR, "[forgeanim] clipe '%s' nao carregou", arquivo);
        return kInvalido;
    }
    LOGF(eINFO, "[forgeanim] clipe '%s': %.3f s", arquivo, (double)clipe.GetDuration());
    return detalhe::gClipeCount++;
}

/// Cria um ator. A posicao de cada clipe em `clipes` e a FAIXA dele no `play`.
/// Comeca tocando a faixa 0, em laco.
[[nodiscard]] inline ActorHandle createActor(const RigHandle rig, const ClipHandle* clipes, const uint32_t quantos)
{
    if (rig >= detalhe::gRigCount || clipes == NULL || quantos == 0 || quantos > kMaxFaixas)
    {
        LOGF(eERROR, "[forgeanim] createActor com esqueleto ou lista de clipes invalida (%u clipes)", quantos);
        return kInvalido;
    }
    for (uint32_t i = 0; i < quantos; ++i)
    {
        if (clipes[i] >= detalhe::gClipeCount)
        {
            LOGF(eERROR, "[forgeanim] createActor: a faixa %u nao tem clipe - o loadClip falhou?", i);
            return kInvalido;
        }
    }

    const ActorHandle h = detalhe::gVagasDeAtor.ocupar();
    if (h == kInvalido)
    {
        LOGF(eERROR, "[forgeanim] limite de %u atores", kMaxAtores);
        return kInvalido;
    }

    detalhe::Ator& a = detalhe::gAtores[TabelaDeRecursos::vagaDe(h)];
    a.faixas = quantos;
    a.falhaLogada = false;


    AnimationDesc desc = {};
    desc.mRig = &detalhe::gRigs[rig];
    desc.mNumLayers = quantos;
    desc.mBlendType = BlendType::MANUAL; // os pesos sao da TransicaoDeClipes
    for (uint32_t i = 0; i < quantos; ++i)
    {
        Clip& clipe = detalhe::gClipes[clipes[i]];
        a.controles[i] = ClipController();
        a.controles[i].Initialize(clipe.GetDuration());
        desc.mLayerProperties[i].mClip = &clipe;
        desc.mLayerProperties[i].mClipController = &a.controles[i];
    }
    a.animacao.Initialize(desc);
    a.animacao.mAutoSetBlendParams = false;
    a.objeto.Initialize(desc.mRig, &a.animacao);
    a.transicao.iniciar(quantos, 0);
    detalhe::amostrar(a, 0.0f);

    return h;
}

inline void destroyActor(const ActorHandle h)
{
    // Zero quadros de espera: um ator nao tem nada na GPU.
    detalhe::gVagasDeAtor.aposentar(h, 0);
    detalhe::gVagasDeAtor.passarQuadro([](const uint32_t vaga) { detalhe::soltar(detalhe::gAtores[vaga]); });
}

/// Passa o ator para `faixa`, em `transicao` segundos.
///
/// Pedir de novo a faixa em LACO que ja toca nao faz nada, entao a cena pode
/// chamar isto todo quadro. Sem laco (um ataque), pedir de novo RECOMECA.
inline void play(const ActorHandle h, const uint32_t faixa, const float transicao = 0.2f, const bool laco = true)
{
    detalhe::Ator* a = detalhe::ator(h);
    if (a == NULL || faixa >= a->faixas)
    {
        return;
    }
    if (laco && a->transicao.alvo() == faixa && a->controles[faixa].mLoop)
    {
        // Ja e ela. So falta honrar o "na hora" de quem interrompe um fade.
        if (transicao <= 0.0f)
        {
            a->transicao.irPara(faixa, 0.0f);
        }
        return;
    }
    ClipController& controle = a->controles[faixa];
    // Um laco que ainda estava saindo de cena continua de onde esta; rebobina-lo
    // enquanto ele tem peso daria um salto.
    if (!laco || a->transicao.peso(faixa) == 0.0f)
    {
        controle.SetTimeRatio(0.0f);
    }
    controle.mLoop = laco;
    a->transicao.irPara(faixa, transicao);
}

/// Avanca o ator e recalcula a pose. Uma vez por quadro.
inline void update(const ActorHandle h, const float dt)
{
    if (detalhe::Ator* a = detalhe::ator(h))
    {
        a->transicao.avancar(dt);
        detalhe::amostrar(*a, dt);
    }
}

/// Poe a faixa atual em `segundos` e recalcula a pose, sem avancar o tempo.
/// E como se compara um quadro com o mesmo quadro no Blender.
///
/// Ferramenta de CONFERENCIA, com `time` e `weight`: nenhum jogo os usa.
inline void setTime(const ActorHandle h, const float segundos)
{
    if (detalhe::Ator* a = detalhe::ator(h))
    {
        ClipController& controle = a->controles[a->transicao.alvo()];
        controle.SetTimeRatio(segundos / controle.mDuration);
        detalhe::amostrar(*a, 0.0f);
    }
}

/// O tempo da faixa atual, em segundos.
[[nodiscard]] inline float time(const ActorHandle h)
{
    const detalhe::Ator* a = detalhe::ator(h);
    if (a == NULL)
    {
        return 0.0f;
    }
    const ClipController& controle = a->controles[a->transicao.alvo()];
    return controle.mTimeRatio * controle.mDuration;
}

/// O peso de uma faixa na pose atual, em [0, 1].
[[nodiscard]] inline float weight(const ActorHandle h, const uint32_t faixa)
{
    const detalhe::Ator* a = detalhe::ator(h);
    return a ? a->transicao.peso(faixa) : 0.0f;
}

/// As matrizes das juntas em espaco de MODELO. Valem ate o proximo `update`.
[[nodiscard]] inline const mat4* jointMatrices(const ActorHandle h)
{
    const detalhe::Ator* a = detalhe::ator(h);
    return a ? a->objeto.mJointModelMats.data() : NULL;
}

[[nodiscard]] inline uint32_t jointCount(const ActorHandle h)
{
    const detalhe::Ator* a = detalhe::ator(h);
    return a ? a->objeto.mRig->mNumJoints : 0u;
}

/// Solta tudo. Chamado pelo casco.
inline void exit()
{
    for (detalhe::Ator& a : detalhe::gAtores)
    {
        if (a.faixas > 0)
        {
            detalhe::soltar(a);
        }
    }
    detalhe::gVagasDeAtor.iniciar(kMaxAtores);
    for (uint32_t i = 0; i < detalhe::gClipeCount; ++i)
    {
        detalhe::gClipes[i].Exit();
    }
    for (uint32_t i = 0; i < detalhe::gRigCount; ++i)
    {
        detalhe::gRigs[i].Exit();
    }
    detalhe::gClipeCount = 0;
    detalhe::gRigCount = 0;
}

} // namespace forgeanim
