#pragma once

// RelogioDaPlaca — quanto a placa de video leva para desenhar um quadro (task 43).
//
// O `RelogioDoQuadro` mede o processador, e nele a placa so aparece como espera. Com a tela a 60
// quadros por segundo, um efeito que dobra o trabalho dela nao muda nada ali, ate o dia em que
// nao cabe mais.
//
// Quem anota as horas e a propria placa, e a resposta chega dois quadros depois. O resultado vai
// para o `forgetempo::relogio()`. **Placa folgada baixa o proprio ritmo** para gastar menos
// energia: compare medidas da mesma cena, na mesma maquina.

#include "RelogioDoQuadro.h"

#include "Common_3/Graphics/Interfaces/IGraphics.h"

namespace forgetempo {

enum class Trecho : uint32_t
{
    Quadro, ///< tudo o que a placa fez
    Tela,   ///< so levar a cena para a tela
    Halo,   ///< so o brilho em volta da luz forte
    Sombra, ///< so os mapas de sombra
    Corpos, ///< so as malhas na tela: opacas, transparentes e particulas
};
inline constexpr uint32_t kTrechos = 5;

class RelogioDaPlaca
{
public:
    void iniciar(Renderer* renderer, Queue* fila, const uint32_t quadros)
    {
        m_renderer = renderer;
        getTimestampFrequency(fila, &m_porSegundo);
        QueryPoolDesc desc = {};
        desc.pName = "Relogio da placa";
        desc.mType = QUERY_TYPE_TIMESTAMP;
        desc.mQueryCount = quadros * kTrechos;
        initQueryPool(renderer, &desc, &m_horas);
        m_anotados = 0;
    }
    void sair()
    {
        if (m_horas)
        {
            exitQueryPool(m_renderer, m_horas);
            m_horas = NULL;
        }
    }

    /// Com a placa ja livre do quadro que usou este `indice`: le o que ela anotou nele.
    void abrir(Cmd* cmd, const uint32_t indice)
    {
        if (m_horas == NULL)
        {
            return;
        }
        m_primeira = indice * kTrechos;
        if (m_anotados & (1u << indice))
        {
            relogio().desenhou({ .quadro = ler(Trecho::Quadro), .tela = ler(Trecho::Tela), .halo = ler(Trecho::Halo),
                                 .sombra = ler(Trecho::Sombra), .corpos = ler(Trecho::Corpos) });
        }
        m_anotados |= 1u << indice;
        m_feitos = 0;
        comecar(cmd, Trecho::Quadro);
    }
    void comecar(Cmd* cmd, const Trecho trecho)
    {
        if (m_horas)
        {
            QueryDesc qual = { m_primeira + static_cast<uint32_t>(trecho) };
            cmdBeginQuery(cmd, m_horas, &qual);
        }
    }
    void acabar(Cmd* cmd, const Trecho trecho)
    {
        if (m_horas)
        {
            QueryDesc qual = { m_primeira + static_cast<uint32_t>(trecho) };
            cmdEndQuery(cmd, m_horas, &qual);
            m_feitos |= 1u << static_cast<uint32_t>(trecho);
        }
    }
    /// Por ultimo, com nenhum alvo ligado.
    void fechar(Cmd* cmd)
    {
        if (m_horas == NULL)
        {
            return;
        }
        for (const Trecho trecho : { Trecho::Tela, Trecho::Halo, Trecho::Sombra, Trecho::Corpos })
        {
            if (!(m_feitos & (1u << static_cast<uint32_t>(trecho)))) // hora que ninguem anotou nao se le
            {
                comecar(cmd, trecho);
                acabar(cmd, trecho);
            }
        }
        acabar(cmd, Trecho::Quadro);
        cmdResolveQuery(cmd, m_horas, m_primeira, kTrechos);
    }

private:
    [[nodiscard]] double ler(const Trecho trecho) const
    {
        QueryData horas = {};
        getQueryData(m_renderer, m_horas, m_primeira + static_cast<uint32_t>(trecho), &horas);
        return horas.mEndTimestamp > horas.mBeginTimestamp
                   ? 1000.0 * (double)(horas.mEndTimestamp - horas.mBeginTimestamp) / m_porSegundo
                   : 0.0;
    }

    Renderer*  m_renderer = NULL;
    QueryPool* m_horas = NULL; ///< NULL = desligado, e nada custa
    double     m_porSegundo = 1.0;
    uint32_t   m_primeira = 0;
    uint32_t   m_anotados = 0; ///< um bit por quadro em voo
    uint32_t   m_feitos = 0; ///< um bit por trecho deste quadro
};

/// O do casco. So anda em quem liga a ponte 3D.
[[nodiscard]] inline RelogioDaPlaca& placa()
{
    static RelogioDaPlaca um;
    return um;
}

} // namespace forgetempo
