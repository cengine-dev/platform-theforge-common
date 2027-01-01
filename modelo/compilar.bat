@echo off
rem Baixa a cengine e o casco se faltarem, e compila o jogo. Aceita mais opcoes do MSBuild, como
rem /p:CengineRoot=C:\...\cengine\ para usar a engine da pasta ao lado em vez da baixada.
setlocal
cd /d "%~dp0"
if not exist "deps\cengine\cengine.props" (
    cmake -S . -B out\cmake
    if errorlevel 1 exit /b 1
)
set "MSBUILD="
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe`) do if not defined MSBUILD set "MSBUILD=%%i"
if not defined MSBUILD (
    echo Nao achei o MSBuild. Instale o Visual Studio com C++.
    exit /b 1
)
"%MSBUILD%" src\platform\theforge\PC_VS2019\__NOME__.sln /p:Configuration=Release /p:Platform=x64 /m:4 /v:m /nologo %*
if errorlevel 1 exit /b 1
echo Pronto: out\theforge\x64\Release\__NOME__\__NOME__.exe
