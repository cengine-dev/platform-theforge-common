// SRT da passagem da cena para a tela (task 43). O C++ o inclui no `ForgeMeshTom.h`.

#pragma once

STRUCT(UniformeDoTom)
{
    // `x` = a exposicao; `y` = o joelho da curva, e 1 corta em vez de comprimir; `z` = a
    // forca do halo, e zero nem o le.
    DATA(float4, ajuste, None);
};

BEGIN_SRT_NO_AB(TomSrtData)
    BEGIN_SRT_SET(PerFrame)
        DECL_CBUFFER(PerFrame, CBUFFER(UniformeDoTom), gTom)
        DECL_TEXTURE(PerFrame, Tex2D(float4), gCena)
        DECL_TEXTURE(PerFrame, Tex2D(float4), gHaloPronto) // menor que a tela (task 44)
    END_SRT_SET(PerFrame)
END_SRT(TomSrtData)
