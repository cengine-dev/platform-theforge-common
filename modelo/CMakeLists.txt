# __TITULO__: a metade que roda sem janela, as regras, com testes. E tambem quem baixa a
# cengine e o casco, nas versoes fixadas aqui, para `deps/`. O executavel (MSBuild, em
# src/platform/theforge) usa as mesmas copias.
#
#     cmake -S . -B out/cmake
cmake_minimum_required(VERSION 3.24)
project(__CHAVE__ LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

set(CENGINE_TAG "__CENGINE__")
set(CASCO_TAG   "__CASCO__")

# So o que o jogo usa. Ligar aqui, no `target_link_libraries` e no .vcxproj.
set(CENGINE_BUILD_ROUTING      OFF CACHE BOOL "" FORCE)
set(CENGINE_BUILD_COLLISION2D  OFF CACHE BOOL "" FORCE)
set(CENGINE_BUILD_CAMERA2D     OFF CACHE BOOL "" FORCE)
set(CENGINE_BUILD_ANIM         OFF CACHE BOOL "" FORCE)
set(CENGINE_BUILD_GRID2D       OFF CACHE BOOL "" FORCE)
set(CENGINE_BUILD_SCENE3D      OFF CACHE BOOL "" FORCE)
set(CENGINE_BUILD_AUDIO3D      OFF CACHE BOOL "" FORCE)
set(CENGINE_BUILD_NAVIGATION3D OFF CACHE BOOL "" FORCE)
set(CENGINE_BUILD_TESTS        OFF CACHE BOOL "" FORCE)

FetchContent_Declare(cengine
    GIT_REPOSITORY https://github.com/cengine-dev/cengine.git
    GIT_TAG        ${CENGINE_TAG}
    SOURCE_DIR     "${CMAKE_CURRENT_SOURCE_DIR}/deps/cengine")
# O casco nao tem CMakeLists: aqui ele so e baixado.
FetchContent_Declare(platform-theforge-common
    GIT_REPOSITORY https://github.com/cengine-dev/platform-theforge-common.git
    GIT_TAG        ${CASCO_TAG}
    SOURCE_DIR     "${CMAKE_CURRENT_SOURCE_DIR}/deps/platform-theforge-common")
FetchContent_MakeAvailable(cengine platform-theforge-common)

file(GLOB_RECURSE REGRAS CONFIGURE_DEPENDS src/jogo/*.cpp)
add_library(regras STATIC ${REGRAS})
target_include_directories(regras PUBLIC src)
target_link_libraries(regras PUBLIC cengine::camera3d cengine::collision3d cengine::core cengine::input cengine::physics3d)

enable_testing()
FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.17.0)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)
file(GLOB TESTES CONFIGURE_DEPENDS test/*.cpp)
add_executable(testes ${TESTES})
target_link_libraries(testes PRIVATE regras gtest_main)
include(GoogleTest)
gtest_discover_tests(testes)
