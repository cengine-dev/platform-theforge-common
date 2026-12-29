#pragma once

// CurvaDeTom — como uma luz mais forte que a tela aparece nela (task 43).
//
// So conta, e a MESMA nos dois lados: o `tom.frag` inclui este arquivo, e os testes tambem. Por
// isso so ha `float` e `return` aqui: e o que C++ e FSL escrevem igual.
//
// `pico` e o maior dos tres canais. Ele comprime, e os outros dois acompanham na mesma
// proporcao: o laranja continua laranja. Cortar canal por canal, como a tela faz sozinha, leva
// o laranja ao amarelo e depois ao branco.

/// Ate o `joelho` (menor que 1) nada muda. Dali em diante sobe cada vez menos, e nunca chega a 1.
inline float comprimirTom(float pico, float joelho)
{
    if (pico <= joelho)
    {
        return pico;
    }
    float resto = 1.0f - joelho;
    return 1.0f - resto * resto / (pico + 1.0f - 2.0f * joelho);
}

/// Quanto clarear rumo ao branco, de 0 a 1, pelo que a compressao tirou. Sem isto, uma luz
/// ofuscante pareceria so uma cor chapada.
inline float clarearTom(float tirado)
{
    return 1.0f - 1.0f / (0.15f * tirado + 1.0f);
}

/// Quanto de `pico` vira halo (task 44): o que passa do `limite`. Cresce cada vez menos e nunca
/// chega a 10, para um ponto ofuscante nao lavar a tela inteira.
inline float sobraDoHalo(float pico, float limite)
{
    if (pico <= limite)
    {
        return 0.0f;
    }
    float sobra = pico - limite;
    return sobra / (1.0f + 0.1f * sobra);
}
