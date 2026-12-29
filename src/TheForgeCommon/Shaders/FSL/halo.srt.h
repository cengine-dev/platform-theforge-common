// SRT das passadas do halo (task 44). O C++ o inclui no `ForgeMeshHalo.h`.

#pragma once

STRUCT(UniformeDoHalo)
{
    // `x` = a exposicao; `y` = onde o halo comeca; `z` = o tamanho dele, de 0 a 1.
    DATA(float4, ajuste, None);
};

BEGIN_SRT_NO_AB(HaloSrtData)
    BEGIN_SRT_SET(PerFrame)
        DECL_CBUFFER(PerFrame, CBUFFER(UniformeDoHalo), gAjusteDoHalo)
        // A imagem de que esta passada le: a cena, ou um degrau do proprio halo.
        DECL_TEXTURE(PerFrame, Tex2D(float4), gFonte)
    END_SRT_SET(PerFrame)
END_SRT(HaloSrtData)
