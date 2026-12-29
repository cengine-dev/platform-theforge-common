#pragma once

// ForgeMistura — o que se desenha por cima do que ja esta na imagem.
//
// Peca INTERNA da ponte 3D. O alfa da imagem fica como estava: ninguem o le. As pontes 2D tem a
// delas, no `ForgeLote.h`, que tambem escreve o alfa.

#include "Common_3/Graphics/Interfaces/IGraphics.h"

namespace forgemistura {

/// `origem` e quanto da cor nova entra: `BC_SRC_ALPHA`, ou `BC_ONE` se ela ja vem multiplicada.
inline BlendStateDesc porCima(const BlendConstant origem = BC_SRC_ALPHA)
{
    BlendStateDesc desc = {};
    desc.mSrcFactors[0] = origem;
    desc.mDstFactors[0] = BC_ONE_MINUS_SRC_ALPHA;
    desc.mSrcAlphaFactors[0] = BC_ZERO;
    desc.mDstAlphaFactors[0] = BC_ONE;
    desc.mBlendModes[0] = BM_ADD;
    desc.mBlendAlphaModes[0] = BM_ADD;
    desc.mColorWriteMasks[0] = COLOR_MASK_ALL;
    desc.mRenderTargetMask = BLEND_STATE_TARGET_0;
    return desc;
}

} // namespace forgemistura
