$ErrorActionPreference = 'Stop'

$scriptDirectory = $PSScriptRoot
$toolchainRoot = Join-Path $scriptDirectory '.toolchain'
$localOmniBin = Join-Path $toolchainRoot 'Library\bin'
$localOmniIdl = Join-Path $localOmniBin 'omniidl.exe'
$localPythonPackages = Join-Path $toolchainRoot 'Lib\site-packages'

if (Test-Path $localOmniIdl) {
    $omniidlPath = $localOmniIdl
    $env:PATH = "$localOmniBin;$env:PATH"
    $env:PYTHONPATH = $localPythonPackages
} else {
    $omniidlCommand = Get-Command 'omniidl' -ErrorAction SilentlyContinue
    if ($null -eq $omniidlCommand) {
        Write-Error 'omniidl est introuvable. Installez omniORB dans cpp-client\.toolchain ou ajoutez omniidl au PATH.'
        exit 1
    }
    $omniidlPath = $omniidlCommand.Source
}

$generatedDirectory = Join-Path $scriptDirectory 'generated'
$idlPath = Join-Path $scriptDirectory '..\Catalogue.idl'
if (!(Test-Path $idlPath)) {
    Write-Error "Le contrat IDL partagé est introuvable : $idlPath"
    exit 1
}

New-Item -ItemType Directory -Force -Path $generatedDirectory | Out-Null
Push-Location $scriptDirectory
try {
    & $omniidlPath -bcxx ("-C" + $generatedDirectory) '..\Catalogue.idl'
    if ($LASTEXITCODE -ne 0) {
        Write-Error "La generation des stubs C++ a echoue (code $LASTEXITCODE)."
        exit $LASTEXITCODE
    }
} finally {
    Pop-Location
}

Write-Output 'Stubs C++ generes depuis ..\Catalogue.idl :'
Get-ChildItem -Path $generatedDirectory -File | Select-Object -ExpandProperty Name
