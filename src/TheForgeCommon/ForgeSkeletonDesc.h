#pragma once

// A DESC do esqueleto, separada do `ForgeSkeleton.h` pela MESMA razao que a do
// forgemesh (ver `ForgeMeshDesc.h`): o `TheForgeWindowDesc` precisa dela por
// valor, e o `TheForgeWindowManager.h` e incluido pelo `main` de todo jogo do
// ecossistema.
//
// Aqui o peso evitado e ainda maior que o do forgemesh. O `ForgeSkeleton.h`
// inclui o `SkeletonBatcher.h` do The-Forge, que arrasta `Rig.h`,
// `AnimatedObject.h` e, por eles, os cabecalhos do **ozz-animation**
// (`skeleton.h`, `span.h`, `archive.h`, `blending_job.h`). Dar isso a quem so
// quer uma janela 2D seria cobrar o pipeline de animacao de quem nao tem
// animacao.

#include <cstdint>

namespace forgeskeleton {

/// Identificador de um esqueleto carregado. `kSemEsqueleto` e o "nao carregou".
///
/// **Hoje so existe o handle 0**, e isso esta escrito no `loadSkeleton`: um
/// esqueleto por processo. O tipo ja e handle para que o dia do segundo nao
/// mude a assinatura de ninguem.
using Handle = uint32_t;
inline constexpr Handle kSemEsqueleto = 0xffffffffu;

/// Configuracao do desenho de esqueleto — fornecida pelo jogo na montagem do
/// casco.
struct SkeletonBatcherDesc
{
    /// false DESLIGA: nenhum buffer, shader ou pipeline e criado, e todas as
    /// funcoes viram no-op. Mesmo espirito do `enabled` do forgemesh.
    ///
    /// **Ao contrario do forgemesh, NAO exige `depth.enabled`.** O motivo esta
    /// no `ForgeSkeleton.h`, e e o ponto de desenho do modulo: o esqueleto
    /// desenha em OVERLAY, sem teste de profundidade, de proposito.
    bool enabled = false;

    /// Desenha os OSSOS (as piramides entre juntas), alem das juntas.
    ///
    /// Ligado, e o que torna a hierarquia visivel: uma junta solta nao diz de
    /// quem e filha. Ver a ressalva sobre juntas COINCIDENTES no
    /// `ForgeSkeleton.h`.
    bool desenharOssos = true;

    /// Raio da bolinha de cada junta, em unidades de MUNDO.
    ///
    /// **E um tamanho absoluto, e nao proporcional ao osso.** O The-Forge tem a
    /// versao proporcional (`AnimatedObject::ComputeJointScales`) e este modulo
    /// nao a usa — a razao esta escrita no `loadSkeleton`, e em uma frase e:
    /// ela da escala ZERO a junta cujo osso ao pai tem comprimento zero, e
    /// sumir com uma junta e a pior coisa que uma ferramenta de conferencia de
    /// hierarquia pode fazer.
    float raioDaJunta = 0.06f;

    /// Frames in flight do casco. Preenchido pelo casco, nao pelo jogo.
    uint32_t frameCount = 2;
};

} // namespace forgeskeleton
