// SRT do forgemesh -- a ponte 3D (task 11), separada por FREQUENCIA (task 18).
//
// **A diferenca entre esta ponte e as tres 2D esta neste arquivo.** O
// `line.vert.fsl` diz por escrito *"sem SRT: este shader nao le recurso
// nenhum"* e recebe posicao ja em NDC, calculada na CPU. Este declara constant
// buffers, e por eles passam as matrizes -- entao a projecao acontece na GPU e
// a geometria pode ficar parada na memoria de video.
//
// Foi a ausencia deste arquivo que obrigou o Vigil a reprojetar vertice a
// vertice, todo quadro, dentro de um batcher de linhas 2D.
//
// ## Dois conjuntos, e cada um muda numa cadencia
//
// Ate a 0.22.1 havia UM conjunto, chamado `PerFrame`, ligado **por desenho**, e
// ele carregava tres coisas que mudam em ritmos diferentes: a camera e a luz
// (por quadro), as matrizes do objeto (por desenho) e o fator de cor (por
// material). O nome mentia, e a luz era **copiada para dentro de cada objeto
// desenhado**.
//
// | conjunto | o que tem | ligado |
// |---|---|---|
// | `PerFrame` | camera, luz, ambiente, modo de conferencia | uma vez por quadro |
// | `PerBatch` | o material: fator de cor + os dois mapas | quando o material muda |
//
// O que e de cada OBJETO (a matriz de modelo) nao tem conjunto: mora num buffer do quadro, `gObjetos`, e
// quem diz ao vertice qual e o dele e um numero por corpo. Assim corpos de malha e material iguais vao num
// comando so (task 55). Ate a 0.54.1 cada corpo ligava um conjunto, o `PerDraw`, e era um comando.
//
// **O ganho nao e so o nome.** O buffer por desenho encolheu de 192 para 64
// bytes, e a luz passou a ser escrita uma vez por quadro em vez de uma vez por
// corpo. E, mais importante para o que vem: a task 14 (skinning) precisa de um
// array de matrizes de junta **por objeto animado**, e agora ha onde poe-lo sem
// empilhar uma quarta cadencia no mesmo buffer.
//
// Este header e compartilhado entre o FSL (via #include nos .fsl) e o C++ (via
// #include no ForgeMesh.h, depois do defaults.h): cada lado expande as macros
// do seu jeito, e e isso que mantem shader e descriptor set em acordo.

#pragma once

// Quantas luzes pontuais um quadro ilumina (task 27). O C++ confere com o
// `kMaxLuzesPontuais` do `ForgeMeshCena.h`.
#define FORGEMESH_MAX_LUZES 8

// -----------------------------------------------------------------------------
// PerFrame -- o que vale para o quadro inteiro
// -----------------------------------------------------------------------------
STRUCT(UniformeDoQuadro)
{
    // `projecao * vista`. **Sem o modelo**: ele vive no `PerDraw`, e o vertex
    // shader faz as duas multiplicacoes.
    //
    // Coluna-maior, como o `mat4` do The-Forge -- por isso o shader usa
    // `mul(matriz, vetor)` com a matriz a ESQUERDA. Inverter a ordem produz uma
    // imagem plausivel e errada.
    DATA(float4x4, viewProj, None);

    // Mundo -> mapa de sombra (task 24). E a camera da LUZ.
    DATA(float4x4, luzViewProj, None);

    // A luz DIRECIONAL.
    //
    // `xyz` = a direcao **de onde a luz VEM** (unitaria, em espaco de mundo).
    // Guardar "de onde vem" e nao "para onde vai" poupa uma negacao por pixel
    // e, mais importante, e o sinal que o `dot(N, L)` espera -- trocar o
    // sentido ilumina exatamente as faces erradas, que e uma imagem plausivel.
    //
    // **`w` nao e usado**, e e so o alinhamento de 16 bytes.
    DATA(float4, luzDirecao, None);

    // `rgb` a cor, `a` a INTENSIDADE (irradiancia, como o `energy` do Sun).
    DATA(float4, luzCor, None);

    // A ambiente, em `xyz`, ja com a intensidade. E o que impede o lado escuro
    // de ser preto puro -- no Blender e o World, e aqui e a mesma ideia.
    DATA(float4, ambiente, None);

    // Quanto ela varia com a altura da normal (task 45): zero com uma cor so.
    DATA(float4, ambienteVaria, None);

    // `x != 0` liga o modo de CONFERENCIA: a cor vira a normal do vertice, sem
    // iluminacao. Ele e do QUADRO, e nao do material -- e uma chave de cena.
    //
    // (Ele devia ser variante de pipeline, e nao um ramo -- task 19.)
    DATA(float4, modoDeConferencia, None);

    // `x` = o lado do mapa de sombra em pontos; **zero desliga a sombra**.
    // `y` = o tamanho de um ponto do mapa, no mundo.
    DATA(float4, sombra, None);

    // O mesmo, para o mapa de LONGE (task 48). `sombraLonge.x` zero: so ha um.
    DATA(float4x4, luzViewProjLonge, None);
    DATA(float4, sombraLonge, None);

    // As luzes PONTUAIS (task 27). `x` = quantas valem.
    DATA(float4, quantasLuzes, None);
    // `xyz` a posicao no mundo, `w` o alcance.
    DATA(float4, luzPosicao[FORGEMESH_MAX_LUZES], None);
    // `rgb` a cor JA multiplicada pela intensidade. `a` nao e usado.
    DATA(float4, luzPontualCor[FORGEMESH_MAX_LUZES], None);
};

// -----------------------------------------------------------------------------
// PerBatch -- o MATERIAL, ligado quando o material muda
// -----------------------------------------------------------------------------
STRUCT(UniformeDoMaterial)
{
    // O FATOR de cor base, multiplicado pelo mapa. Sem mapa, o mapa e branco
    // 1x1 e sobra so o fator -- que e como *"material sem mapa e um valor
    // constante, nao um erro"* se realiza sem um `if`.
    //
    // Ele morava no buffer POR DESENHO ate a 0.22.1: dois objetos com o mesmo
    // material reescreviam o mesmo numero duas vezes, e "material" nao era uma
    // unidade que se pudesse ligar de uma vez.
    //
    // `a` e a OPACIDADE (task 25). Em 1 o corpo e opaco, e o alfa do mapa nao conta.
    DATA(float4, baseColor, None);
};

// -----------------------------------------------------------------------------
// O objeto: um por corpo, em `gObjetos`
// -----------------------------------------------------------------------------
STRUCT(DadosDoObjeto)
{
    // A matriz de MODELO. Ela posiciona o corpo e leva a normal ao espaco de
    // MUNDO, que e onde a luz vive. Sem ela, girar o objeto giraria a
    // iluminacao junto -- um defeito que parece "a luz esta presa no objeto".
    //
    // A normal usa a inversa-transposta dela, calculada no vertex shader (ver
    // `mesh_normal.h.fsl`), e por isso escala desigual e permitida.
    //
    // **Escala negativa nao e.** Ela inverte o enrolamento dos triangulos, e o
    // descarte de faces passa a esconder a frente do corpo.
    //
    // Em quatro COLUNAS, e nao `float4x4`: ver o `gJuntas`.
    DATA(float4, x, None);
    DATA(float4, y, None);
    DATA(float4, z, None);
    DATA(float4, origem, None);

    // `x` = o indice da PRIMEIRA junta deste objeto no `gJuntas`. So o
    // `mesh_skin.vert` le. `yzw` completam os 16 bytes.
    DATA(uint4, juntas, None);
};

BEGIN_SRT_NO_AB(MeshSrtData)
    BEGIN_SRT_SET(PerFrame)
        DECL_CBUFFER(PerFrame, CBUFFER(UniformeDoQuadro), gQuadro)
        // As matrizes de junta de TODOS os corpos animados do quadro, uma atras
        // da outra (task 14). Um buffer por quadro, e nao um por objeto: o que
        // cada objeto guarda e o indice da primeira.
        //
        // `float4` (quatro COLUNAS por junta) e nao `float4x4`: a ordem de uma
        // matriz dentro de um buffer estruturado depende de flag de compilador
        // e de API, e transposta ela deforma de um jeito plausivel.
        DECL_BUFFER(PerFrame, Buffer(float4), gJuntas)
        DECL_BUFFER(PerFrame, Buffer(DadosDoObjeto), gObjetos)
    END_SRT_SET(PerFrame)

    // **Nao ha sampler declarado**: o `defaults.h` ja publica onze samplers
    // ESTATICOS (`gSamplerTrilinearWrap` e companhia, em `space 100`). Declarar
    // um proprio seria um recurso a mais para ligar por material sem nada a
    // decidir por material.
    BEGIN_SRT_SET(PerBatch)
        DECL_CBUFFER(PerBatch, CBUFFER(UniformeDoMaterial), gMaterial)
        DECL_TEXTURE(PerBatch, Tex2D(float4), gMapaDeCor)
        DECL_TEXTURE(PerBatch, Tex2D(float4), gMapaDeNormal)
        // O mapa de sombra e do QUADRO, e mora aqui porque o PerFrame tambem e
        // ligado no passe que o DESENHA: uma textura nao pode estar ligada para
        // leitura enquanto e o alvo.
        DECL_TEXTURE(PerBatch, Tex2D(float), gMapaDeSombra)
        DECL_TEXTURE(PerBatch, Tex2D(float), gMapaDeSombraLonge)
    END_SRT_SET(PerBatch)
END_SRT(MeshSrtData)
