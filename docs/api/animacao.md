# animacao

Gerado por `tools/api.js` da cengine: não edite. Só as assinaturas; o porquê e os casos de borda estão no cabeçalho.

## src/TheForgeCommon/ForgeAnimation.h

ForgeAnimation — esqueletos, clipes e ATORES (task 14, itens 1 e 2).

```cpp
/// Os tres sao da `TabelaDeRecursos`: o handle do que ja foi solto nao passa a apontar para quem ocupou o lugar.
inline constexpr uint32_t kInvalido = 0xffffffffu;
inline constexpr uint32_t kMaxRigs = 8;
inline constexpr uint32_t kMaxClipes = 64;
inline constexpr uint32_t kMaxAtores = 1024;
/// Carrega um `skeleton.ozz`, relativo ao `RD_ANIMATIONS`.
inline RigHandle loadRig(const char* arquivo);
/// Solta um esqueleto.
inline bool unloadRig(const RigHandle h);
/// O indice da junta com este nome (o do osso no Blender), para ler em `jointMatrices`: e como se acha a mao (task 28).
inline uint32_t findJoint(const RigHandle rig, const char* nome);
/// Carrega um clipe, relativo ao `RD_ANIMATIONS`.
inline ClipHandle loadClip(const char* arquivo);
/// Solta um clipe.
inline bool unloadClip(const ClipHandle h);
/// Cria um ator.
inline ActorHandle createActor(const RigHandle rig, const ClipHandle* clipes, const uint32_t quantos);
inline void destroyActor(const ActorHandle h);
/// Passa o ator para `faixa`, em `transicao` segundos.
inline void play(const ActorHandle h, const uint32_t faixa, const float transicao = 0.2f, const bool laco = true);
/// O ator ganha uma camada.
inline bool setLayer(const ActorHandle h, const uint32_t junta);
/// A camada passa a tocar `faixa`.
inline void playLayer(const ActorHandle h, const uint32_t faixa, const float transicao = 0.2f, const bool laco = true);
/// Os ossos da camada voltam ao que o corpo toca.
inline void stopLayer(const ActorHandle h, const float transicao = 0.2f);
/// Quanto a camada toma tambem do resto do corpo.
inline void spreadLayer(const ActorHandle h, const float quanto, const float transicao = 0.2f);
/// Gira a camada em volta do eixo vertical do modelo, que passa pela origem dele; vale a partir do `update` seguinte.
inline void twistLayer(const ActorHandle h, const float radianos);
/// O ritmo de uma faixa so.
inline void setSpeed(const ActorHandle h, const uint32_t faixa, const float ritmo);
/// Avanca o ator e recalcula a pose.
inline void update(const ActorHandle h, const float dt);
/// Poe a faixa atual em `segundos` e recalcula a pose, sem avancar o tempo.
inline void setTime(const ActorHandle h, const float segundos);
/// O tempo da faixa atual, em segundos.
inline float time(const ActorHandle h);
/// O peso de uma faixa na pose atual, em [0, 1], nos ossos fora da camada.
inline float weight(const ActorHandle h, const uint32_t faixa);
/// E nos ossos da camada.
inline float layerWeight(const ActorHandle h, const uint32_t faixa);
/// As matrizes das juntas em espaco de MODELO.
inline const mat4* jointMatrices(const ActorHandle h);
inline uint32_t jointCount(const ActorHandle h);
/// Onde a junta esta.
inline cengine::math3d::Vec3 jointPosition(const ActorHandle h, const uint32_t junta);
/// Gira a junta, com tudo o que sai dela, em volta dela mesma.
inline void rotateJoint(const ActorHandle h, const uint32_t junta, const cengine::math3d::Quat& giro);
/// Uma perna, ou um braco: a coxa, a canela e o pe.
struct Limb {
    uint32_t root = kInvalido;
    uint32_t mid = kInvalido;
    uint32_t end = kInvalido;
};
/// As tres juntas pelos nomes.
inline Limb findLimb(const RigHandle rig, const char* raiz, const char* dobra, const char* ponta);
/// Leva a ponta do membro a `alvo`, com a dobra para o lado de `para`.
inline bool bendLimb(const ActorHandle h, const Limb& membro, const cengine::math3d::Vec3& alvo, const cengine::math3d::Vec3& para);
/// Quantos existem agora.
struct Stats {
    uint32_t rigs = 0;
    uint32_t clipes = 0;
    uint32_t atores = 0;
    uint32_t falhas = 0; // esqueletos, clipes, juntas e atores pedidos que nao vieram; o log diz quais
};
inline Stats stats();
/// Solta tudo.
inline void exit();
```

## src/TheForgeCommon/PassoDoCorpo.h

PassoDoCorpo — para onde apontam as pernas de quem olha para um lado e anda para outro
(task 42).

```cpp
struct AjusteDoPasso {
    float maiorTorcao = 1.2f; // do tronco sobre as pernas, para cada lado
    float folga = 0.26f; // alem de 90 graus, antes de trocar frente por tras; evita o vaivem
    float tronco = 25.0f; // radianos por segundo: meia-volta em 0,13 s
    float pernas = 14.0f; // idem, das pernas sob o tronco
};
class PassoDoCorpo {
    static constexpr float kPi = 3.14159265f;
    /// O mesmo angulo, entre -pi e pi.
    static float dobrar(const float angulo);
    void iniciar(const float giro);
    /// `olhar` e para onde o tronco quer apontar; `rumo`, para onde o corpo anda, e so vale se ele `anda`.
    void avancar(const float olhar, const bool anda, const float rumo, const float dt, const AjusteDoPasso& ajuste = {});
    /// Para onde o tronco aponta.
    float tronco() const;
    /// Para onde as pernas apontam: e o giro com que se desenha o corpo.
    float pernas() const;
    /// Quanto torcer o tronco sobre elas, no `twistLayer`.
    float torcao() const;
    /// O passo toca ao contrario.
    bool paraTras() const;
};
```

## src/TheForgeCommon/PesNoChao.h

Os pes de um ator no chao torto (task 53): le as pernas que a animacao deixou, pergunta ao
`cengine::collision3d::Feet` onde cada pe vai, e dobra as pernas ate la.

```cpp
/// `body` e onde o corpo se desenha antes de descer: posicao e giro em pe.
inline cengine::collision3d::Feet::Pose plantFeet(const ActorHandle h, const std::span<const Limb> legs, cengine::collision3d::Feet& feet, const cengine::math3d::Transform& body, const cengine::collision3d::Solids& solids, const float dt, const cengine::collision3d::FeetSettings& settings = {}, const bool standing = true);
```
