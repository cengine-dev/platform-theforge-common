# O casco ainda serve aos projetos antigos? Compila e linka um consumidor como eles,
# sem tocar em nenhum. Precisa da cengine e do The-Forge nas pastas irmas, e das
# bibliotecas Release do The-Forge, que qualquer jogo do workspace ja constroi.
#
#     powershell -ExecutionPolicy Bypass -File test\projeto-antigo.ps1

$ErrorActionPreference = 'Stop'
$projeto = Join-Path $PSScriptRoot 'projeto-antigo\PC_VS2019\ProjetoAntigo.vcxproj'

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$msbuild = & $vswhere -version '[16.0,17.0)' -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (-not $msbuild) { throw 'MSBuild do Visual Studio 2019 nao encontrado' }

# Do zero: um cabecalho apagado ou uma pasta a menos passaria com objetos velhos.
& $msbuild $projeto /t:Rebuild /p:Configuration=Release /p:Platform=x64 /v:m /nologo
if ($LASTEXITCODE -ne 0) {
    Write-Host 'QUEBROU: os projetos antigos deixariam de compilar com este casco.'
    exit 1
}
Write-Host 'OK: os projetos antigos continuam compilando com este casco.'
