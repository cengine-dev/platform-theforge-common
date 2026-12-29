#include "ForgeAudio.h"

#include "TabelaDeRecursos.h"
#include "VozesDeAudio.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>

// XAudio2 2.9: vem no Windows 10 SDK e nao exige COM inicializado (ao contrario
// da 2.7, que era um objeto COM de verdade). Sem redistribuivel, sem terceiros.
// NENHUM header do The-Forge entra aqui — de proposito. O Config.h dele fixa
// `_WIN32_WINNT` em **Windows 7**, e o `xaudio2.h` do SDK recusa qualquer alvo
// anterior ao Windows 8 (a versao antiga vivia no DirectX SDK). Misturar os dois
// da erro de compilacao ou, pior, um device que nao abre em silencio.
//
// Entao este arquivo e uma ilha Win32 pura: ele NAO loga (nao conhece o ILog) —
// ele DEVOLVE o erro, e quem loga e o composition root do jogo.
//
// (Mecanica extraida das copias identicas do breakout e do mario-bros — ver o
// header. As RECEITAS nao estao aqui: cada jogo monta a sua tabela.)
#define WIN32_LEAN_AND_MEAN

#include <objbase.h>
#include <windows.h>
#include <xaudio2.h>

namespace forgeaudio {

namespace {

constexpr float kTwoPi = 6.28318530718f;

/// Onda QUADRADA — a voz do arcade. Senoide soaria macia demais para um jogo
/// de 8 bits.
float square(const float phase)
{
    return std::fmod(phase, kTwoPi) < kTwoPi * 0.5f ? 1.0f : -1.0f;
}

} // namespace

std::vector<int16_t> synth(const float fromHz, const float toHz, const double seconds, const float volume,
                           const float decay)
{
    const auto count = static_cast<size_t>(AudioPlayer::kSampleRate * seconds);

    std::vector<int16_t> samples(count);
    float                phase = 0.0f;

    for (size_t i = 0; i < count; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(count); // 0..1
        const float hz = fromHz + (toHz - fromHz) * t;

        phase += kTwoPi * hz / static_cast<float>(AudioPlayer::kSampleRate);

        const float envelope = std::exp(-decay * t);
        const float value = square(phase) * envelope * volume;

        samples[i] = static_cast<int16_t>(std::clamp(value, -1.0f, 1.0f) * 32767.0f);
    }

    return samples;
}

std::vector<int16_t> concat(const std::vector<std::vector<int16_t>>& parts)
{
    std::vector<int16_t> all;
    for (const auto& part: parts)
    {
        all.insert(all.end(), part.begin(), part.end());
    }
    return all;
}

struct AudioPlayer::Impl
{
    IXAudio2*               engine = nullptr;
    IXAudio2MasteringVoice* master = nullptr;
    IXAudio2SourceVoice*    voices[kVoiceCount] = {};
    Voz                     tocando[kVoiceCount] = {};
    uint32_t                ordem = 0;

    IXAudio2SourceVoice* loops[kLoopCount] = {};
    TabelaDeRecursos     vagas{ kLoopCount };

    /// Troca o que a voz toca, e comeca. O XAudio2 le `samples` direto, sem copiar.
    static bool comecar(IXAudio2SourceVoice& voz, const std::vector<int16_t>& samples, const bool repete)
    {
        voz.Stop();
        voz.FlushSourceBuffers();

        XAUDIO2_BUFFER buffer = {};
        buffer.AudioBytes = static_cast<UINT32>(samples.size() * sizeof(int16_t));
        buffer.pAudioData = reinterpret_cast<const BYTE*>(samples.data());
        buffer.Flags = XAUDIO2_END_OF_STREAM;
        buffer.LoopCount = repete ? XAUDIO2_LOOP_INFINITE : 0;
        return SUCCEEDED(voz.SubmitSourceBuffer(&buffer)) && SUCCEEDED(voz.Start());
    }

    /// O XAudio2 vai do valor de antes ao novo em 1 ms, medido: nao faz clique.
    void ajustar(IXAudio2SourceVoice& voz, const float volume, const float pan) const
    {
        const Ouvidos o = ouvidos(volume, pan);
        const float   matriz[2] = { o.esquerdo, o.direito };
        voz.SetOutputMatrix(master, 1, 2, matriz);
    }
};

AudioPlayer::~AudioPlayer() { shutdown(); }

bool AudioPlayer::init(std::vector<std::vector<int16_t>> samples)
{
    // A tabela vem PRONTA do jogo (receitas via synth/concat): o mecanismo nao
    // sabe o que e um "pulo" ou uma "espada" — so toca o indice pedido.
    // Um `init()` sobre outro ja aberto vazava o `Impl` anterior -- e, pior,
    // trocava o `m_samples` que as vozes vivas estavam LENDO (o XAudio2 le o
    // buffer direto dali, sem copiar). Fechar antes e a unica ordem segura.
    shutdown();

    m_samples = std::move(samples);

    auto* impl = new Impl();

    // O XAudio2 exige apartamento COM inicializado nesta thread. O The-Forge nao
    // o faz por nos, e o erro que isso produz e mudo (o device simplesmente nao
    // abre) — o breakout tropecou nisso primeiro (breakout task 06).
    // RPC_E_CHANGED_MODE = alguem ja inicializou com outro modelo, o que serve.
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    m_ownsCom = SUCCEEDED(com);

    if (const HRESULT hr = XAudio2Create(&impl->engine, 0, XAUDIO2_DEFAULT_PROCESSOR); FAILED(hr))
    {
        m_lastError = static_cast<uint32_t>(hr);
        delete impl;
        return false; // sem audio: o jogo roda mudo, e isso NAO e um erro fatal
    }

    // Dois canais sempre: e para eles que o `ouvidos` faz a conta. Numa caixa com mais, o
    // Windows distribui.
    if (const HRESULT hr = impl->engine->CreateMasteringVoice(&impl->master, 2); FAILED(hr))
    {
        m_lastError = static_cast<uint32_t>(hr);
        impl->engine->Release();
        delete impl;
        return false;
    }

    WAVEFORMATEX format = {};
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 1;
    format.nSamplesPerSec = kSampleRate;
    format.wBitsPerSample = 16;
    format.nBlockAlign = format.nChannels * format.wBitsPerSample / 8;
    format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;

    // Um pool de vozes com o MESMO formato: qualquer som pode tocar em qualquer
    // voz, e sons simultaneos (espada + dano) nao se atropelam.
    for (auto& voice: impl->voices)
    {
        if (FAILED(impl->engine->CreateSourceVoice(&voice, &format)))
        {
            voice = nullptr;
        }
    }
    for (auto& loop: impl->loops)
    {
        if (FAILED(impl->engine->CreateSourceVoice(&loop, &format)))
        {
            loop = nullptr;
        }
    }

    m_impl = impl;
    return true;
}

void AudioPlayer::shutdown()
{
    // **O COM sai FORA da guarda do `m_impl`, e essa e a correcao.**
    //
    // Ate aqui esta funcao comecava com `if (!m_impl) return;` -- e um `init()`
    // que falhasse depois do `CoInitializeEx` (sem placa de som, XAudio2 que nao
    // abre) devolvia `false` com `m_impl` nulo. O `CoUninitialize` nunca
    // acontecia: o apartamento COM ficava inicializado pelo resto do processo,
    // JUSTO no caminho que o cabecalho descreve como "degradacao normal".
    //
    // A ordem importa: as vozes primeiro (elas leem `m_samples`), o COM por
    // ultimo.
    if (m_impl)
    {
        desligarVozes();
    }

    if (m_ownsCom)
    {
        CoUninitialize();
        m_ownsCom = false;
    }
}

void AudioPlayer::desligarVozes()
{
    const auto destruir = [](IXAudio2SourceVoice*& voz) {
        if (voz)
        {
            voz->Stop();
            voz->DestroyVoice();
            voz = nullptr;
        }
    };
    std::for_each(std::begin(m_impl->voices), std::end(m_impl->voices), destruir);
    std::for_each(std::begin(m_impl->loops), std::end(m_impl->loops), destruir);

    if (m_impl->master)
    {
        m_impl->master->DestroyVoice();
    }
    if (m_impl->engine)
    {
        m_impl->engine->Release();
    }

    delete m_impl;
    m_impl = nullptr;
}

void AudioPlayer::play(const cengine::audio::SoundId id) { play(id, 1.0f, 0.0f); }

// O buffer aponta para m_samples, que vive enquanto o AudioPlayer viver. Por isso o player
// NAO pode morrer antes das vozes pararem (o shutdown() cuida disso, nesta ordem).
void AudioPlayer::play(const cengine::audio::SoundId id, const float volume, const float pan)
{
    if (!m_impl || id >= m_samples.size() || m_samples[id].empty() || !(volume > 0.0f))
    {
        return; // mudo (sem device), id fora da tabela ou inaudivel: no-op seguro
    }

    for (size_t i = 0; i < kVoiceCount; ++i)
    {
        XAUDIO2_VOICE_STATE estado = {};
        if (m_impl->voices[i])
        {
            m_impl->voices[i]->GetState(&estado, XAUDIO2_VOICE_NOSAMPLESPLAYED);
        }
        m_impl->tocando[i].livre = estado.BuffersQueued == 0;
    }
    const size_t i = escolherVoz(m_impl->tocando, kVoiceCount, volume);
    if (i == kNenhumaVoz || !m_impl->voices[i])
    {
        return;
    }
    m_impl->tocando[i] = { .livre = false, .volume = volume, .ordem = ++m_impl->ordem };
    m_impl->ajustar(*m_impl->voices[i], volume, pan);
    Impl::comecar(*m_impl->voices[i], m_samples[id], false);
}

LoopHandle AudioPlayer::startLoop(const cengine::audio::SoundId id, const float volume, const float pan)
{
    if (!m_impl || id >= m_samples.size() || m_samples[id].empty())
    {
        return kSemLoop;
    }
    const LoopHandle loop = m_impl->vagas.ocupar();
    if (loop == TabelaDeRecursos::kInvalido)
    {
        return kSemLoop;
    }
    if (IXAudio2SourceVoice* const voz = m_impl->loops[TabelaDeRecursos::vagaDe(loop)])
    {
        m_impl->ajustar(*voz, volume, pan);
        Impl::comecar(*voz, m_samples[id], true);
    }
    return loop;
}

void AudioPlayer::setLoop(const LoopHandle loop, const float volume, const float pan)
{
    if (m_impl && m_impl->vagas.vale(loop))
    {
        if (IXAudio2SourceVoice* const voz = m_impl->loops[TabelaDeRecursos::vagaDe(loop)])
        {
            m_impl->ajustar(*voz, volume, pan);
        }
    }
}

/// So cala: o `Stop` do XAudio2 corta a onda no meio, e isso e um clique. A voz para de fato
/// quando outro som ocupar a vaga.
void AudioPlayer::stopLoop(const LoopHandle loop)
{
    setLoop(loop, 0.0f, 0.0f);
    if (m_impl && m_impl->vagas.aposentar(loop, 0))
    {
        m_impl->vagas.passarQuadro([](uint32_t) {});
    }
}

void AudioPlayer::stopLoops()
{
    if (!m_impl)
    {
        return;
    }
    for (IXAudio2SourceVoice* const voz: m_impl->loops)
    {
        if (voz)
        {
            m_impl->ajustar(*voz, 0.0f, 0.0f);
        }
    }
    m_impl->vagas.aposentarTodas();
}

} // namespace forgeaudio
