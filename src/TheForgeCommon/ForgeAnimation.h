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
#include <deque>

#include "Common_3/Resources/AnimationSystem/Animation/AnimatedObject.h"
#include "Common_3/Resources/AnimationSystem/Animation/Animation.h"
#include "Common_3/Resources/AnimationSystem/Animation/Clip.h"
#include "Common_3/Resources/AnimationSystem/Animation/ClipController.h"
#include "Common_3/Resources/AnimationSystem/Animation/ClipMask.h"
#include "Common_3/Resources/AnimationSystem/Animation/Rig.h"
#include "Common_3/Utilities/Interfaces/ILog.h"
#include "Common_3/Utilities/Math/MathTypes.h"

#include <cengine/math3d/Limb.hpp>
#include <cengine/math3d/Transform.hpp>

#include "CamadasDeClipes.h"
#include "ForgeMatriz.h"
#include "PassoDoCorpo.h"
#include "TabelaDeRecursos.h"

namespace forgeanim {

static_assert(kMaxFaixas == MAX_NUM_CLIPS, "o teto de clipes do The-Forge mudou");

/// Os tres sao da `TabelaDeRecursos`: o handle do que ja foi solto nao passa a
/// apontar para quem ocupou o lugar.
using RigHandle = uint32_t;
using ClipHandle = uint32_t;
using ActorHandle = uint32_t;
inline constexpr uint32_t kInvalido = 0xffffffffu;

inline constexpr uint32_t kMaxRigs = 8;
inline constexpr uint32_t kMaxClipes = 64;
inline constexpr uint32_t kMaxAtores = 1024;

namespace detalhe {

struct Ator
{
    uint32_t          faixas = 0; // zero = vaga livre
    RigHandle         rig = kInvalido;
    ClipHandle        clipes[kMaxFaixas] = {};
    bool              falhaLogada = false;
    AnimatedObject    objeto;
    Animation         animacao;
    ClipController    controles[kMaxFaixas];
    CamadasDeClipes   pesos;
    uint32_t          junta = kInvalido; // onde a camada comeca; sem ela, nao ha mascaras
    ClipMask          mascaras[kMaxFaixas];
    float             torcao = 0.0f; // da camada, em volta do eixo vertical do modelo
};

inline Rig              gRigs[kMaxRigs];
inline Clip             gClipes[kMaxClipes];
inline std::deque<Ator> gAtores; // cresce com o uso, e quem ja esta nao muda de lugar
inline TabelaDeRecursos gVagasDeRig{ kMaxRigs };
inline TabelaDeRecursos gVagasDeClipe{ kMaxClipes };
inline TabelaDeRecursos gVagasDeAtor{ kMaxAtores };
inline uint32_t         gFalhas = 0; // ver `Stats::falhas`

/// O esqueleto carregado. NULL para handle invalido. Quem guardar o ponteiro
/// (o `forgeskeleton`) tem de `prender` o handle em `gVagasDeRig`.
inline Rig* rig(const RigHandle h) { return gVagasDeRig.vale(h) ? &gRigs[TabelaDeRecursos::vagaDe(h)] : NULL; }

inline Clip* clipe(const ClipHandle h)
{
    return gVagasDeClipe.vale(h) ? &gClipes[TabelaDeRecursos::vagaDe(h)] : NULL;
}

inline Ator* ator(const ActorHandle h)
{
    return gVagasDeAtor.vale(h) ? &gAtores[TabelaDeRecursos::vagaDe(h)] : NULL;
}

inline void aplicarPesos(Ator& a)
{
    for (uint32_t i = 0; i < a.faixas; ++i)
    {
        const float resto = a.pesos.pesoNoResto(i);
        if (a.junta == kInvalido)
        {
            a.controles[i].mWeight = resto;
            continue;
        }
        // O peso do clipe e o maior dos dois: com zero ele nem e amostrado. A mascara diz que
        // parte disso vale em cada osso.
        const float camada = a.pesos.pesoNaCamada(i);
        const float maior = resto > camada ? resto : camada;
        a.controles[i].mWeight = maior;
        if (maior > 0.0f)
        {
            for (Vector4& quatroJuntas : a.mascaras[i].GetJointWeights())
            {
                quatroJuntas = Vector4(resto / maior);
            }
            // O comentario dela diz que zera os outros ossos. Nao zera, e e do que se precisa.
            a.mascaras[i].SetAllChildrenOf((int32_t)a.junta, camada / maior);
        }
    }
}

/// Um clipe que volta comeca do inicio. Um laco que ainda estava saindo de cena continua de onde
/// esta: rebobina-lo enquanto ele tem peso daria um salto.
inline void recomecar(Ator& a, const uint32_t faixa, const bool laco)
{
    if (!laco || a.pesos.parada(faixa))
    {
        a.controles[faixa].SetTimeRatio(0.0f);
    }
    a.controles[faixa].mLoop = laco;
}

/// Leva `junta` e tudo o que sai dela. As matrizes ja sao as do modelo: mexer em cada uma por fora move o
/// conjunto inteiro.
inline void levarDaJunta(Ator& a, const uint32_t junta, const mat4& como)
{
    ozz::animation::IterateJointsDF(
        a.objeto.mRig->mSkeleton,
        [&a, &como](const int32_t j, int32_t) { a.objeto.mJointModelMats[j] = como * a.objeto.mJointModelMats[j]; }, (int32_t)junta);
}

inline bool amostrar(Ator& a, const float dt)
{
    aplicarPesos(a);
    if (a.objeto.Update(dt))
    {
        if (a.junta != kInvalido && a.torcao != 0.0f)
        {
            levarDaJunta(a, a.junta, mat4::rotationY(a.torcao));
        }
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
    gVagasDeRig.largar(a.rig);
    for (uint32_t i = 0; i < a.faixas; ++i)
    {
        gVagasDeClipe.largar(a.clipes[i]);
        if (a.junta != kInvalido)
        {
            a.mascaras[i].Exit();
        }
    }
    a.junta = kInvalido;
    a.torcao = 0.0f;
    a.faixas = 0;
}

// O `Exit` dos dois solta a memoria e deixa a contagem de juntas e a duracao: na
// vaga reaproveitada, um arquivo que falta pareceria carregado. Dai o objeto novo.
inline void soltarRig(const uint32_t vaga)
{
    gRigs[vaga].Exit();
    gRigs[vaga] = Rig();
}
inline void soltarClipe(const uint32_t vaga)
{
    gClipes[vaga].Exit();
    gClipes[vaga] = Clip();
}

/// Zero quadros de espera: nada da animacao esta na GPU.
inline bool soltarSeLivre(TabelaDeRecursos& vagas, const uint32_t h, void (*const soltar)(uint32_t), const char* oQue)
{
    if (const uint32_t usos = vagas.presos(h); usos > 0)
    {
        LOGF(eERROR, "[forgeanim] %s em uso por %u nao pode ser solto - destrua os atores antes", oQue, usos);
        return false;
    }
    const bool soltou = vagas.aposentar(h, 0);
    vagas.passarQuadro(soltar);
    return soltou;
}

} // namespace detalhe

/// Carrega um `skeleton.ozz`, relativo ao `RD_ANIMATIONS`.
[[nodiscard]] inline RigHandle loadRig(const char* arquivo)
{
    const RigHandle h = detalhe::gVagasDeRig.ocupar();
    if (h == kInvalido)
    {
        ++detalhe::gFalhas;
        LOGF(eERROR, "[forgeanim] limite de %u esqueletos carregando '%s'", kMaxRigs, arquivo);
        return kInvalido;
    }
    Rig& rig = *detalhe::rig(h);
    rig.Initialize(RD_ANIMATIONS, arquivo);
    if (rig.mNumJoints == 0)
    {
        ++detalhe::gFalhas;
        LOGF(eERROR, "[forgeanim] esqueleto '%s' nao carregou", arquivo);
        detalhe::soltarSeLivre(detalhe::gVagasDeRig, h, detalhe::soltarRig, "esqueleto");
        return kInvalido;
    }
    LOGF(eINFO, "[forgeanim] esqueleto '%s': %u juntas", arquivo, rig.mNumJoints);
    return h;
}

/// Solta um esqueleto. Quem troca de fase chega aqui pelo `PacoteDeRecursos`.
///
/// Quem o usa (um ator, ou o `forgeskeleton`) tem de sair antes: em uso, ele FICA, com
/// log, e a funcao devolve false. A memoria e a vaga voltam na hora: nada disto esta na
/// GPU. Handle invalido ou ja solto devolve false, calado.
inline bool unloadRig(const RigHandle h)
{
    return detalhe::soltarSeLivre(detalhe::gVagasDeRig, h, detalhe::soltarRig, "esqueleto");
}

/// O indice da junta com este nome (o do osso no Blender), para ler em
/// `jointMatrices`: e como se acha a mao (task 28). Percorre os nomes: chamar uma vez, ao carregar.
///
/// `kInvalido` quando nao ha, com log. **Conferir antes de usar como indice.**
[[nodiscard]] inline uint32_t findJoint(const RigHandle rig, const char* nome)
{
    Rig* const    r = detalhe::rig(rig);
    const int32_t junta = r ? r->FindJoint(nome) : -1;
    if (junta < 0)
    {
        ++detalhe::gFalhas;
        LOGF(eERROR, "[forgeanim] o esqueleto nao tem a junta '%s'", nome);
        return kInvalido;
    }
    return (uint32_t)junta;
}

/// Carrega um clipe, relativo ao `RD_ANIMATIONS`.
[[nodiscard]] inline ClipHandle loadClip(const char* arquivo)
{
    const ClipHandle h = detalhe::gVagasDeClipe.ocupar();
    if (h == kInvalido)
    {
        ++detalhe::gFalhas;
        LOGF(eERROR, "[forgeanim] limite de %u clipes carregando '%s'", kMaxClipes, arquivo);
        return kInvalido;
    }
    Clip& clipe = *detalhe::clipe(h);
    clipe.Initialize(RD_ANIMATIONS, arquivo, NULL);
    if (!(clipe.GetDuration() > 0.0f))
    {
        ++detalhe::gFalhas;
        LOGF(eERROR, "[forgeanim] clipe '%s' nao carregou", arquivo);
        detalhe::soltarSeLivre(detalhe::gVagasDeClipe, h, detalhe::soltarClipe, "clipe");
        return kInvalido;
    }
    LOGF(eINFO, "[forgeanim] clipe '%s': %.3f s", arquivo, (double)clipe.GetDuration());
    return h;
}

/// Solta um clipe. As regras sao as do `unloadRig`.
inline bool unloadClip(const ClipHandle h)
{
    return detalhe::soltarSeLivre(detalhe::gVagasDeClipe, h, detalhe::soltarClipe, "clipe");
}

/// Cria um ator. A posicao de cada clipe em `clipes` e a FAIXA dele no `play`.
/// Comeca tocando a faixa 0, em laco.
[[nodiscard]] inline ActorHandle createActor(const RigHandle rig, const ClipHandle* clipes, const uint32_t quantos)
{
    if (detalhe::rig(rig) == NULL || clipes == NULL || quantos == 0 || quantos > kMaxFaixas)
    {
        ++detalhe::gFalhas;
        LOGF(eERROR, "[forgeanim] createActor com esqueleto ou lista de clipes invalida (%u clipes)", quantos);
        return kInvalido;
    }
    for (uint32_t i = 0; i < quantos; ++i)
    {
        if (detalhe::clipe(clipes[i]) == NULL)
        {
            ++detalhe::gFalhas;
            LOGF(eERROR, "[forgeanim] createActor: a faixa %u nao tem clipe - o loadClip falhou?", i);
            return kInvalido;
        }
    }

    const ActorHandle h = detalhe::gVagasDeAtor.ocupar();
    if (h == kInvalido)
    {
        ++detalhe::gFalhas;
        LOGF(eERROR, "[forgeanim] limite de %u atores", kMaxAtores);
        return kInvalido;
    }

    const uint32_t vaga = TabelaDeRecursos::vagaDe(h);
    while (detalhe::gAtores.size() <= vaga)
    {
        detalhe::gAtores.emplace_back();
    }
    detalhe::Ator& a = detalhe::gAtores[vaga];
    a.faixas = quantos;
    a.falhaLogada = false;
    a.rig = rig;
    detalhe::gVagasDeRig.prender(rig);

    AnimationDesc desc = {};
    desc.mRig = detalhe::rig(rig);
    desc.mNumLayers = quantos;
    desc.mBlendType = BlendType::MANUAL; // os pesos sao das CamadasDeClipes
    for (uint32_t i = 0; i < quantos; ++i)
    {
        Clip& clipe = *detalhe::clipe(clipes[i]);
        a.clipes[i] = clipes[i];
        detalhe::gVagasDeClipe.prender(clipes[i]);
        a.controles[i] = ClipController();
        a.controles[i].Initialize(clipe.GetDuration());
        desc.mLayerProperties[i].mClip = &clipe;
        desc.mLayerProperties[i].mClipController = &a.controles[i];
    }
    a.animacao.Initialize(desc);
    a.animacao.mAutoSetBlendParams = false;
    a.objeto.Initialize(desc.mRig, &a.animacao);
    a.pesos.iniciar(quantos, 0);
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
    if (laco && a->pesos.alvoDoCorpo() == faixa && a->controles[faixa].mLoop)
    {
        // Ja e ela. So falta honrar o "na hora" de quem interrompe um fade.
        if (transicao <= 0.0f)
        {
            a->pesos.irPara(faixa, 0.0f);
        }
        return;
    }
    detalhe::recomecar(*a, faixa, laco);
    a->pesos.irPara(faixa, transicao);
}

// Um corpo que faz duas coisas (tasks 41 e 42), daqui ate o `setSpeed`.
//
//     forgeanim::setLayer(ator, forgeanim::findJoint(rig, "tronco")); // uma vez
//     forgeanim::play(ator, kAndando);                                // as pernas
//     forgeanim::playLayer(ator, kGolpe, 0.05f, false);               // do tronco para cima
//     forgeanim::stopLayer(ator, 0.12f);                              // o golpe acabou

/// O ator ganha uma camada: `junta` e tudo o que sai dela. Uma por ator. Vazia, nada muda.
inline bool setLayer(const ActorHandle h, const uint32_t junta)
{
    detalhe::Ator* a = detalhe::ator(h);
    if (a == NULL || junta >= a->objeto.mRig->mNumJoints)
    {
        ++detalhe::gFalhas;
        LOGF(eERROR, "[forgeanim] setLayer com ator ou junta invalida");
        return false;
    }
    if (a->junta == kInvalido)
    {
        for (uint32_t i = 0; i < a->faixas; ++i)
        {
            a->mascaras[i].Initialize(a->objeto.mRig);
            a->animacao.mClipMasks[i] = &a->mascaras[i];
        }
    }
    a->junta = junta;
    return true;
}

/// A camada passa a tocar `faixa`. As regras sao as do `play`, e quem nao tem camada e ignorado.
///
/// O tempo de um clipe e um so: a mesma faixa no corpo e na camada toca junto nos dois.
inline void playLayer(const ActorHandle h, const uint32_t faixa, const float transicao = 0.2f, const bool laco = true)
{
    detalhe::Ator* a = detalhe::ator(h);
    if (a == NULL || a->junta == kInvalido || faixa >= a->faixas)
    {
        return;
    }
    if (!laco || a->pesos.alvoDaCamada() != faixa || !a->controles[faixa].mLoop || a->pesos.forca() == 0.0f)
    {
        detalhe::recomecar(*a, faixa, laco);
        a->pesos.porCima(faixa, transicao);
    }
}

/// Os ossos da camada voltam ao que o corpo toca. Pode ser a cada quadro.
inline void stopLayer(const ActorHandle h, const float transicao = 0.2f)
{
    if (detalhe::Ator* a = detalhe::ator(h))
    {
        a->pesos.tirarDeCima(transicao);
    }
}

/// Quanto a camada toma tambem do resto do corpo: 0, nada; 1, ela e o corpo inteiro. E como um
/// golpe usa as pernas de quem esta parado, e as larga quando ele anda. Pode ser a cada quadro.
inline void spreadLayer(const ActorHandle h, const float quanto, const float transicao = 0.2f)
{
    if (detalhe::Ator* a = detalhe::ator(h))
    {
        a->pesos.espalhar(quanto, transicao);
    }
}

/// Gira a camada em volta do eixo vertical do modelo, que passa pela origem dele; vale a partir do
/// `update` seguinte. O corpo se desenha com o giro das pernas, e o `PassoDoCorpo` diz os dois.
///
/// Giro das pernas mais torcao e o giro do tronco: o que esta na mao fica onde estaria com o corpo
/// inteiro virado para la.
inline void twistLayer(const ActorHandle h, const float radianos)
{
    if (detalhe::Ator* a = detalhe::ator(h))
    {
        a->torcao = radianos;
    }
}

/// O ritmo de uma faixa so: 1 e o do Blender, e negativo toca ao contrario. O passo acelera, e o golpe nao.
inline void setSpeed(const ActorHandle h, const uint32_t faixa, const float ritmo)
{
    detalhe::Ator* a = detalhe::ator(h);
    if (a != NULL && faixa < a->faixas)
    {
        a->controles[faixa].mPlaybackSpeed = ritmo;
    }
}

/// Avanca o ator e recalcula a pose. Uma vez por quadro.
inline void update(const ActorHandle h, const float dt)
{
    if (detalhe::Ator* a = detalhe::ator(h))
    {
        a->pesos.avancar(dt);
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
        ClipController& controle = a->controles[a->pesos.alvoDoCorpo()];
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
    const ClipController& controle = a->controles[a->pesos.alvoDoCorpo()];
    return controle.mTimeRatio * controle.mDuration;
}

/// O peso de uma faixa na pose atual, em [0, 1], nos ossos fora da camada.
[[nodiscard]] inline float weight(const ActorHandle h, const uint32_t faixa)
{
    const detalhe::Ator* a = detalhe::ator(h);
    return a ? a->pesos.pesoNoResto(faixa) : 0.0f;
}

/// E nos ossos da camada. De conferencia, como o `weight`.
[[nodiscard]] inline float layerWeight(const ActorHandle h, const uint32_t faixa)
{
    const detalhe::Ator* a = detalhe::ator(h);
    return a ? a->pesos.pesoNaCamada(faixa) : 0.0f;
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

// Mexer na pose depois da animacao (task 52), daqui ate o `stats`.
//
//     const forgeanim::Limb perna = forgeanim::findLimb(rig, "coxa_d", "canela_d", "pe_d"); // uma vez
//     forgeanim::update(ator, dt);
//     forgeanim::bendLimb(ator, perna, alvo, { 0, 0, 1 });  // o pe vai ao alvo, com o joelho para a frente
//
// Tudo no espaco do MODELO, como o `jointMatrices`, e so ate o proximo `update`: chame todo quadro.

/// Onde a junta esta. Handle ou indice invalido devolve a origem.
[[nodiscard]] inline cengine::math3d::Vec3 jointPosition(const ActorHandle h, const uint32_t junta)
{
    if (junta >= jointCount(h))
    {
        return {};
    }
    const vec3 p = jointMatrices(h)[junta].getTranslation();
    return { p.getX(), p.getY(), p.getZ() };
}

/// Gira a junta, com tudo o que sai dela, em volta dela mesma.
inline void rotateJoint(const ActorHandle h, const uint32_t junta, const cengine::math3d::Quat& giro)
{
    if (junta < jointCount(h))
    {
        const cengine::math3d::Vec3 eixo = jointPosition(h, junta);
        detalhe::levarDaJunta(*detalhe::ator(h), junta,
                              deColunaMaior(cengine::math3d::matrix({ .position = eixo - rotate(giro, eixo), .rotation = giro }).m));
    }
}

/// Uma perna, ou um braco: a coxa, a canela e o pe.
struct Limb
{
    uint32_t root = kInvalido;
    uint32_t mid = kInvalido;
    uint32_t end = kInvalido;
};

/// As tres juntas pelos nomes. A que faltar fica `kInvalido`, com log, e o `bendLimb` ignora o membro.
[[nodiscard]] inline Limb findLimb(const RigHandle rig, const char* raiz, const char* dobra, const char* ponta)
{
    return { findJoint(rig, raiz), findJoint(rig, dobra), findJoint(rig, ponta) };
}

/// Leva a ponta do membro a `alvo`, com a dobra para o lado de `para`. Ela guarda a inclinacao que a animacao
/// lhe deu. As regras sao as do `cengine::math3d::bend`. `false`: nao alcancou, e ficou o mais perto que da.
inline bool bendLimb(const ActorHandle h, const Limb& membro, const cengine::math3d::Vec3& alvo, const cengine::math3d::Vec3& para)
{
    const uint32_t juntas = jointCount(h);
    if (membro.root >= juntas || membro.mid >= juntas || membro.end >= juntas)
    {
        return false;
    }
    const auto b = cengine::math3d::bend(jointPosition(h, membro.root), jointPosition(h, membro.mid), jointPosition(h, membro.end), alvo, para);
    rotateJoint(h, membro.root, b.upper);
    rotateJoint(h, membro.mid, b.lower);
    rotateJoint(h, membro.end, inverse(b.lower * b.upper));
    return b.reached;
}

/// Quantos existem agora. Subindo a cada troca de cena, alguem esqueceu de soltar.
struct Stats
{
    uint32_t rigs = 0;
    uint32_t clipes = 0;
    uint32_t atores = 0;
    uint32_t falhas = 0; // esqueletos, clipes, juntas e atores pedidos que nao vieram; o log diz quais
};
[[nodiscard]] inline Stats stats()
{
    return { detalhe::gVagasDeRig.vivos(), detalhe::gVagasDeClipe.vivos(), detalhe::gVagasDeAtor.vivos(),
             detalhe::gFalhas };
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
    for (uint32_t i = 0; i < kMaxClipes; ++i)
    {
        detalhe::soltarClipe(i);
    }
    for (uint32_t i = 0; i < kMaxRigs; ++i)
    {
        detalhe::soltarRig(i);
    }
    detalhe::gVagasDeClipe.iniciar(kMaxClipes);
    detalhe::gVagasDeRig.iniciar(kMaxRigs);
    detalhe::gFalhas = 0;
}

} // namespace forgeanim
