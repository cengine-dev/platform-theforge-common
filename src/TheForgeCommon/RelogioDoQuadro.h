#pragma once

// RelogioDoQuadro — onde o tempo de cada quadro foi parar (task 39).
//
// Um engasgo isolado nao aparece na media. O casco parte cada quadro em cinco, e escreve no
// log o que passar de `kLento`:
//
//     [wm] quadro 812 lento: 86.4 ms (janela 0.1, placa 70.2, jogo 3.0, envio 0.5, tela 12.6), ...
//
//     janela  mensagens do Windows, e refazer a tela quando ela muda de tamanho
//     placa   esperar a placa de video terminar um quadro anterior
//     jogo    ler as teclas, as regras e montar o desenho
//     envio   entregar o quadro a placa
//     tela    entregar a imagem ao Windows, que tambem espera a vez da tela
//
// O **processador** e quanto o Windows de fato deixou esta thread rodar, em passos de uns
// 16 ms: `jogo` alto com processador perto de zero e o jogo parado, esperando ou sem a vez.
//
// So conta, sem The-Forge: quem le os relogios de verdade e o `TheForgeWindowManager`.

#include <cstdint>
#include <optional>

namespace forgetempo {

enum class Parte
{
    Janela,
    Placa,
    Jogo,
    Envio,
    Tela
};
inline constexpr int kPartes = 5;

/// Em ms. A 60 quadros por segundo, passar disto e perder pelo menos uma vez da tela.
inline constexpr double kLento = 25.0;

struct Quadro
{
    uint32_t numero = 0; ///< desde o ultimo `tirar`
    double   total = 0.0;
    double   partes[kPartes] = {};
    double   processador = 0.0;
};

/// Quanto a placa de video levou para desenhar, em ms (ver `RelogioDaPlaca.h`). Zero em quem nao mede.
struct Desenho
{
    double quadro = 0.0; ///< tudo
    double tela = 0.0;   ///< dentro dele, levar a cena para a tela
    double halo = 0.0;   ///< dentro dele, o brilho em volta da luz forte
    double sombra = 0.0; ///< dentro dele, os mapas de sombra
    double corpos = 0.0; ///< dentro dele, as malhas na tela: opacas, transparentes e particulas
};

inline constexpr double Desenho::* kPartesDoDesenho[] = { &Desenho::quadro, &Desenho::tela, &Desenho::halo, &Desenho::sombra, &Desenho::corpos };

struct Resumo
{
    uint32_t quadros = 0;
    uint32_t lentos = 0;
    double   media = 0.0;
    double   pior = 0.0;
    uint32_t qualFoiOPior = 0;
    Desenho  desenho;     ///< a media
    Desenho  piorDesenho; ///< o maior de cada um, que podem ser de quadros diferentes
};

/// Os tempos entram em ms, contados de um ponto qualquer.
class RelogioDoQuadro
{
public:
    /// Um quadro comeca, e com isso o anterior acaba. Devolve o anterior, quando ele conta.
    std::optional<Quadro> comecar(const double agora, const double processador)
    {
        std::optional<Quadro> pronto;
        if (m_conta)
        {
            m_quadro.total = agora - m_inicio;
            m_quadro.processador = processador - m_processador;
            m_quadro.numero = ++m_resumo.quadros;
            m_soma += m_quadro.total;
            m_resumo.lentos += m_quadro.total > kLento ? 1u : 0u;
            if (m_quadro.total > m_resumo.pior)
            {
                m_resumo.pior = m_quadro.total;
                m_resumo.qualFoiOPior = m_quadro.numero;
            }
            pronto = m_quadro;
        }
        m_quadro = {};
        m_conta = true;
        m_inicio = m_ultimo = agora;
        m_processador = processador;
        return pronto;
    }

    /// Tudo desde a marca anterior foi desta parte.
    void acabou(const Parte parte, const double agora)
    {
        m_quadro.partes[static_cast<int>(parte)] += agora - m_ultimo;
        m_ultimo = agora;
    }

    /// A placa responde dois quadros depois: esta medida nao e do quadro em andamento.
    void desenhou(const Desenho& d)
    {
        m_ultimoDesenho = d;
        ++m_desenhos;
        for (double Desenho::* const qual : kPartesDoDesenho)
        {
            m_somaDosDesenhos.*qual += d.*qual;
            if (d.*qual > m_resumo.piorDesenho.*qual)
            {
                m_resumo.piorDesenho.*qual = d.*qual;
            }
        }
    }
    [[nodiscard]] const Desenho& ultimoDesenho() const { return m_ultimoDesenho; }

    /// O resumo ate aqui, e comeca outro. O quadro em andamento nao entra em nenhum dos dois:
    /// quem chama no fim de uma carga nao quer a carga na conta.
    Resumo tirar()
    {
        Resumo pronto = m_resumo;
        pronto.media = pronto.quadros > 0 ? m_soma / pronto.quadros : 0.0;
        if (m_desenhos > 0)
        {
            for (double Desenho::* const qual : kPartesDoDesenho)
            {
                pronto.desenho.*qual = m_somaDosDesenhos.*qual / m_desenhos;
            }
        }
        m_somaDosDesenhos = {};
        m_desenhos = 0;
        m_resumo = {};
        m_soma = 0.0;
        m_conta = false;
        return pronto;
    }

private:
    Quadro m_quadro;
    Resumo m_resumo;
    double m_soma = 0.0;
    double m_inicio = 0.0;
    double m_ultimo = 0.0;
    double m_processador = 0.0;
    Desenho  m_ultimoDesenho;
    Desenho  m_somaDosDesenhos;
    uint32_t m_desenhos = 0;
    bool   m_conta = false; ///< o quadro em andamento
};

/// O do casco. O jogo so chama `tirar`, por exemplo a cada fase.
[[nodiscard]] inline RelogioDoQuadro& relogio()
{
    static RelogioDoQuadro um;
    return um;
}

} // namespace forgetempo
