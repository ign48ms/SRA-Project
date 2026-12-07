<<<<<<< HEAD
# Lancer depuis le dossier corba/ :
#   powershell -ExecutionPolicy Bypass -File .\demo.ps1
$cp = "lib/gson-2.10.1.jar;."
$sources = Get-ChildItem -Recurse -Filter *.java | ForEach-Object { $_.FullName }
javac -encoding UTF-8 -cp $cp $sources
if ($LASTEXITCODE -ne 0) { Write-Host "Echec de la compilation"; exit 1 }

Start-Process powershell -ArgumentList "-NoExit","-Command","orbd -ORBInitialPort 1050"
Start-Sleep -Seconds 3
Start-Process powershell -ArgumentList "-NoExit","-Command","java '-Dfile.encoding=UTF-8' -cp '$cp' Server -ORBInitialPort 1050 -ORBInitialHost localhost"
Start-Sleep -Seconds 4

[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
java "-Dfile.encoding=UTF-8" -cp $cp Client -ORBInitialPort 1050 -ORBInitialHost localhost
=======
$ErrorActionPreference = 'Stop'
$corbaDirectory = $PSScriptRoot
$classpath = 'lib/gson-2.10.1.jar;.'

Push-Location $corbaDirectory
try {
    $sources = Get-ChildItem -Recurse -Filter *.java | ForEach-Object { $_.FullName }
    javac -encoding UTF-8 -cp $classpath $sources
    if ($LASTEXITCODE -ne 0) {
        throw "La compilation Java a échoué (code $LASTEXITCODE)."
    }

    Start-Process powershell.exe -WorkingDirectory $corbaDirectory `
        -ArgumentList @('-NoExit', '-Command', 'orbd -ORBInitialPort 1050')
    Start-Sleep -Seconds 4

    $serverCommand = "java `"-Dfile.encoding=UTF-8`" -cp `"$classpath`" Server -ORBInitialPort 1050 -ORBInitialHost localhost"
    Start-Process powershell.exe -WorkingDirectory $corbaDirectory `
        -ArgumentList @('-NoExit', '-Command', $serverCommand)
    Start-Sleep -Seconds 6

    chcp 65001 | Out-Null
    [Console]::OutputEncoding = [System.Text.Encoding]::UTF8
    java '-Dfile.encoding=UTF-8' -cp $classpath Client -ORBInitialPort 1050 -ORBInitialHost localhost
    if ($LASTEXITCODE -ne 0) {
        throw "Le client Java a échoué (code $LASTEXITCODE)."
    }
} finally {
    Pop-Location
}
>>>>>>> corba-demo
