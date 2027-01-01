# A suite da parte do casco que nao depende do The-Forge: cabecalhos de conta pura.
#
#     cmake -S test -B out/test && cmake --build out/test && ctest --test-dir out/test
#
# **Este arquivo mora aqui, e nao na raiz, de proposito.** Os jogos baixam o casco
# com `FetchContent_MakeAvailable`, que entra em qualquer CMakeLists da raiz: a suite
# passaria a ser compilada por eles. Quem compila o casco e o MSBuild, pelo `.props`.
cmake_minimum_required(VERSION 3.23)
project(casco_testes LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

# So a camera, para conferir a escolha das luzes com uma matriz de verdade.
foreach(modulo ROUTING COLLISION2D INPUT AUDIO CAMERA2D ANIM GRID2D COLLISION3D TESTS)
    set(CENGINE_BUILD_${modulo} OFF CACHE BOOL "" FORCE)
endforeach()
FetchContent_Declare(cengine
    GIT_REPOSITORY https://github.com/cengine-dev/cengine.git
    GIT_TAG        0.43.0)
FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.17.0)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(cengine googletest)

add_executable(casco_testes
    CamadasDeClipesTest.cpp
    CurvaDeTomTest.cpp
    EsferasDaMalhaTest.cpp
    LoteDoQuadroTest.cpp
    LotesDeDesenhoTest.cpp
    PassoDoCorpoTest.cpp
    LuzAmbienteTest.cpp
    LuzesPontuaisTest.cpp
    ParticulasTest.cpp
    PonteiroPresoTest.cpp
    RegistroDaTravaTest.cpp
    RelogioDoQuadroTest.cpp
    SombraDirecionalTest.cpp
    TabelaDeRecursosTest.cpp
    TransicaoDeClipesTest.cpp
    VozesDeAudioTest.cpp
)
target_include_directories(casco_testes PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../src/TheForgeCommon")
target_link_libraries(casco_testes PRIVATE cengine::camera3d gtest_main)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(casco_testes PRIVATE -Wall -Wextra)
endif()

enable_testing()
include(GoogleTest)
gtest_discover_tests(casco_testes)
