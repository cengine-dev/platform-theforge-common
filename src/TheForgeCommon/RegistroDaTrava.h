#pragma once

// RegistroDaTrava — em que desenho a placa de video parou (task 46).
//
// Quando ela para de responder, o Windows diz so que parou. Com `TheForgeWindowDesc::registroDaTrava`,
// a placa anota cada desenho que comeca e que termina, e o log ganha:
//
//     [trava] parou no meio de um quadro, em 'opacos': 'fosso/lajes.bin' (37 de 112)
//     [trava] parou no meio de um quadro, em 'opacos': de 'fosso/lajes.bin' a 'cubo.bin' (37 a 39 de 112)
//
// Ela faz varios desenhos ao mesmo tempo: o segundo caso diz quais estavam em andamento.
//
// **Leia varias quedas, e nao uma.** Sempre no mesmo desenho, a suspeita e dele. Cada vez num lugar, e
// da maquina.
//
// So conta, sem The-Forge: quem fala com a placa e o `ForgeTrava.h`.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace forgetrava {

/// Um nome posto entre os comandos de um quadro.
struct Marca
{
    std::string nome;
    bool        trecho = false; ///< o comeco de uma parte do quadro, e nao de um desenho dela
};

/// Um quadro entregue a placa. Os dois numeros sao dela, e contam as marcas a partir de 1.
struct Quadro
{
    std::vector<Marca> marcas;
    uint32_t           comecou = 0;  ///< a ultima marca a que ela chegou
    uint32_t           terminou = 0; ///< tudo o que vem antes desta marca acabou
};

/// Em que parte do quadro, e em que desenhos, a placa estava. Vazio se ela nao estava no meio dele.
[[nodiscard]] inline std::string onde(const Quadro& q)
{
    const uint32_t total = (uint32_t)q.marcas.size();
    if (q.comecou == 0 || q.comecou > total || q.terminou >= total)
    {
        return {}; // nem comecou, ou so faltava a marca do fim
    }
    const uint32_t de = (std::max)(q.terminou, 1u) - 1u; // os parenteses: o Windows tem uma macro `max`
    const uint32_t ate = (std::max)(q.comecou - 1u, de);

    std::string trecho;
    for (uint32_t i = 0; i <= de; ++i)
    {
        if (q.marcas[i].trecho)
        {
            trecho = q.marcas[i].nome;
        }
    }
    const std::string lugar = "em '" + trecho + "'";
    const std::string conta = " (" + std::to_string(de + 1) + (ate > de ? " a " + std::to_string(ate + 1) : "") + " de " + std::to_string(total) + ")";
    if (de == ate)
    {
        return lugar + (q.marcas[de].trecho ? "" : ": '" + q.marcas[de].nome + "'") + conta;
    }
    return lugar + ": de '" + q.marcas[de].nome + "' a '" + q.marcas[ate].nome + "'" + conta;
}

} // namespace forgetrava
