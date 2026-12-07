$ErrorActionPreference = 'Stop'

$clientDirectory = Join-Path $PSScriptRoot 'cpp-client'
$toolchainDirectory = Join-Path $clientDirectory '.toolchain'
$omniidl = Join-Path $toolchainDirectory 'Library\bin\omniidl.exe'

if (!(Test-Path $omniidl)) {
    throw 'omniORB est introuvable. Suivez d''abord la section « Client C++ » de README.md.'
}

$env:PATH = "$(Join-Path $toolchainDirectory 'Library\bin');$env:PATH"
Push-Location $clientDirectory
try {
    .\generate_stubs.ps1
    if ($LASTEXITCODE -ne 0) {
        throw "La génération des stubs a échoué (code $LASTEXITCODE)."
    }

    $vswhere = 'C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe'
    if (!(Test-Path $vswhere)) {
        throw 'vswhere.exe est introuvable. Installez Visual Studio Build Tools avec la charge de travail C++.'
    }

    $vsInstallation = (& $vswhere -latest -products '*' `
        -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
        -property installationPath | Select-Object -First 1).Trim()
    if ([string]::IsNullOrWhiteSpace($vsInstallation)) {
        throw 'Aucune installation MSVC x64 n''a été trouvée.'
    }

    $vcvars = Join-Path $vsInstallation 'VC\Auxiliary\Build\vcvars64.bat'
    if (!(Test-Path $vcvars)) {
        throw "vcvars64.bat est introuvable : $vcvars"
    }

    $buildDirectory = Join-Path $clientDirectory 'build'
    New-Item -ItemType Directory -Force -Path $buildDirectory | Out-Null

    $compile = 'call "{0}" >nul && set "INCLUDE={1}\Library\include;!INCLUDE!" && set "LIB={1}\Library\lib;!LIB!" && set "PATH={1}\Library\bin;!PATH!" && cd /d "{2}" && cl /nologo /std:c++14 /utf-8 /EHsc /MD /D__WIN32__ /D__x86__ /I "{3}\generated" "{3}\client.cpp" "{3}\generated\CatalogueSK.cc" /Fe:catalogue-client.exe /link omniORB4_rt.lib omniDynamic4_rt.lib COS4_rt.lib omnithread_rt.lib'
    $compile = $compile -f $vcvars, (Resolve-Path $toolchainDirectory).Path, $buildDirectory, $clientDirectory
    & $env:ComSpec /v:on /c $compile
    if ($LASTEXITCODE -ne 0) {
        throw "La compilation C++ a échoué (code $LASTEXITCODE)."
    }

    chcp 65001 | Out-Null
    [Console]::OutputEncoding = [System.Text.Encoding]::UTF8
    & (Join-Path $buildDirectory 'catalogue-client.exe')
    if ($LASTEXITCODE -ne 0) {
        throw "Le client C++ a échoué (code $LASTEXITCODE)."
    }
} finally {
    Pop-Location
}
