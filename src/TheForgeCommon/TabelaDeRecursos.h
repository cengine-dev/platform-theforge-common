#pragma once

// TabelaDeRecursos — qual handle ainda vale, e quando a vaga dele volta (task 20).
//
// Sem The-Forge: a suite do `diorama` a
// cobre.
//
// Resolve tres problemas de liberar um recurso no meio do jogo:
//
// - **a GPU ainda esta desenhando os quadros anteriores.** O recurso e aposentado
//   na hora e solto alguns quadros depois, sem parar para esperar;
// - **outro recurso pode depender dele**, como um ator do esqueleto. Quem depende o
//   `prender`, e preso ele nao se aposenta;
// - **alguem pode ter guardado o handle.** Cada vaga tem uma geracao, que muda ao
//   ser aposentada: o handle antigo deixa de valer, e nao passa a apontar para o
//   recurso que ocupou o lugar.

#include <cstdint>
#include <vector>

class TabelaDeRecursos
{
public:
    static constexpr uint32_t kInvalido = 0xffffffffu;

    TabelaDeRecursos() = default;
    explicit TabelaDeRecursos(const uint32_t capacidade) { iniciar(capacidade); }

    /// Vaga nos 16 bits baixos, geracao nos altos.
    [[nodiscard]] static constexpr uint32_t vagaDe(const uint32_t handle) { return handle & 0xffffu; }

    void iniciar(const uint32_t capacidade)
    {
        m_vagas.assign(capacidade < 0xffffu ? capacidade : 0xfffeu, Vaga{});
    }

    [[nodiscard]] uint32_t capacidade() const { return static_cast<uint32_t>(m_vagas.size()); }
    [[nodiscard]] bool     temVaga() const { return primeiraLivre() < capacidade(); }

    /// O handle do novo recurso, ou `kInvalido` sem vaga.
    [[nodiscard]] uint32_t ocupar()
    {
        const uint32_t i = primeiraLivre();
        if (i == capacidade())
        {
            return kInvalido;
        }
        m_vagas[i].estado = Estado::Viva;
        return (m_vagas[i].geracao << 16) | i;
    }

    [[nodiscard]] bool vale(const uint32_t handle) const
    {
        const uint32_t i = vagaDe(handle);
        return i < capacidade() && m_vagas[i].estado == Estado::Viva && m_vagas[i].geracao == (handle >> 16);
    }

    /// O handle deixa de valer agora; a vaga so volta depois de `quadros` chamadas
    /// de `passarQuadro`. False se ele ja nao valia, ou se alguem o prende.
    bool aposentar(const uint32_t handle, const uint32_t quadros)
    {
        if (!vale(handle) || presos(handle) > 0)
        {
            return false;
        }
        Vaga& v = m_vagas[vagaDe(handle)];
        v.estado = Estado::Esperando;
        v.quadros = quadros;
        v.geracao = (v.geracao + 1u) & 0xffffu;
        return true;
    }

    /// Todos os handles deixam de valer, e as vagas voltam agora. Para quando nada mais usa
    /// nenhum deles.
    void aposentarTodas()
    {
        for (Vaga& v : m_vagas)
        {
            v.geracao = (v.geracao + (v.estado == Estado::Viva ? 1u : 0u)) & 0xffffu;
            v.estado = Estado::Livre;
            v.presos = 0;
        }
    }

    /// Mais um que depende dele. Cada `prender` pede um `largar`.
    void prender(const uint32_t handle)
    {
        if (vale(handle))
        {
            ++m_vagas[vagaDe(handle)].presos;
        }
    }
    void largar(const uint32_t handle)
    {
        if (presos(handle) > 0)
        {
            --m_vagas[vagaDe(handle)].presos;
        }
    }
    [[nodiscard]] uint32_t presos(const uint32_t handle) const
    {
        return vale(handle) ? m_vagas[vagaDe(handle)].presos : 0u;
    }

    /// Uma vez por quadro. Chama `soltar(vaga)` para cada recurso que a GPU ja
    /// terminou de usar.
    template <typename Soltar>
    void passarQuadro(Soltar soltar)
    {
        for (uint32_t i = 0; i < capacidade(); ++i)
        {
            Vaga& v = m_vagas[i];
            if (v.estado == Estado::Esperando && (v.quadros == 0 || --v.quadros == 0))
            {
                soltar(i);
                v.estado = Estado::Livre;
            }
        }
    }

    [[nodiscard]] uint32_t vivos() const { return contar(Estado::Viva); }
    [[nodiscard]] uint32_t esperando() const { return contar(Estado::Esperando); }

private:
    enum class Estado : uint8_t
    {
        Livre,
        Viva,
        Esperando,
    };
    struct Vaga
    {
        uint32_t geracao = 0;
        uint32_t quadros = 0;
        uint32_t presos = 0;
        Estado   estado = Estado::Livre;
    };

    [[nodiscard]] uint32_t primeiraLivre() const
    {
        uint32_t i = 0;
        while (i < capacidade() && m_vagas[i].estado != Estado::Livre)
        {
            ++i;
        }
        return i;
    }
    [[nodiscard]] uint32_t contar(const Estado estado) const
    {
        uint32_t n = 0;
        for (const Vaga& v : m_vagas)
        {
            n += v.estado == estado ? 1u : 0u;
        }
        return n;
    }

    std::vector<Vaga> m_vagas;
};
