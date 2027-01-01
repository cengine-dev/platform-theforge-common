# audio

Gerado por `tools/api.js` da cengine: não edite. Só as assinaturas; o porquê e os casos de borda estão no cabeçalho.

## src/TheForgeCommon/ForgeAudio.h

forgeaudio (task 05): o BACKEND XAudio2 da porta `cengine::audio::Player`,
extraido das copias identicas do breakout e do mario-bros (conferidas linha a
linha na revisao pos-cengine-0.9.0) e validado pelo zelda, o 3o consumidor.

```cpp
/// Um som que se repete, do `startLoop` ao `stopLoop`.
inline constexpr LoopHandle kSemLoop = 0xffffffffu;
/// Sintetiza um blip de onda QUADRADA (a voz do arcade): frequencia varrendo de `fromHz` a `toHz`, com decaimento exponencial (ataque instantaneo + queda rapida).
std::vector<int16_t> synth(float fromHz, float toHz, double seconds, float volume, float decay);
/// Cola varios blips em sequencia (fanfarras, descidas de game over).
std::vector<int16_t> concat(const std::vector<std::vector<int16_t>>& parts);
/// PCM 16-bit mono.
class AudioPlayer final: public cengine::audio::Player {
    static constexpr uint32_t kSampleRate = 44100;
    /// Vozes simultaneas dos sons que acabam sozinhos.
    static constexpr size_t kVoiceCount = 8;
    /// Os que se repetem tem vozes so deles: golpe nenhum corta uma musica.
    static constexpr size_t kLoopCount = 16;
    ~AudioPlayer() override;
    /// Abre o device com a TABELA de samples do jogo (indice = SoundId do catalogo dele; as receitas sao construidas com synth/concat).
    bool init(std::vector<std::vector<int16_t>> samples);
    void shutdown();
    /// A porta: toca o som `id` da tabela.
    void play(cengine::audio::SoundId id) override;
    /// `volume` de 0 a 1, `pan` de -1 (esquerda) a 1 (direita): o que a `audio3d::hear` da.
    void play(cengine::audio::SoundId id, float volume, float pan);
    template <typename Sound> requires std::is_enum_v<Sound> void play(const Sound sound, const float volume, const float pan);
    /// Toca `id` sem parar, do comeco ao fim e de volta.
    LoopHandle startLoop(cengine::audio::SoundId id, float volume = 1.0f, float pan = 0.0f);
    template <typename Sound> requires std::is_enum_v<Sound> LoopHandle startLoop(const Sound sound, const float volume = 1.0f, const float pan = 0.0f);
    /// Pode ser a cada quadro.
    void setLoop(LoopHandle loop, float volume, float pan);
    void stopLoop(LoopHandle loop);
    void stopLoops(); // todos
    /// HRESULT do ultimo erro (0 se nao houve).
    uint32_t lastError() const;
};
```
