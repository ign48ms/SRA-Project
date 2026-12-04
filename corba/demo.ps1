# Run from the corba/ folder:
#   powershell -ExecutionPolicy Bypass -File .\demo.ps1
$cp = "lib/gson-2.10.1.jar;."
$sources = Get-ChildItem -Recurse -Filter *.java | ForEach-Object { $_.FullName }
javac -encoding UTF-8 -cp $cp $sources
if ($LASTEXITCODE -ne 0) { Write-Host "Compilation failed"; exit 1 }

Start-Process powershell -ArgumentList "-NoExit","-Command","orbd -ORBInitialPort 1050"
Start-Sleep -Seconds 4
Start-Process powershell -ArgumentList "-NoExit","-Command","java '-Dfile.encoding=UTF-8' -cp '$cp' Server -ORBInitialPort 1050 -ORBInitialHost localhost"
Start-Sleep -Seconds 6

chcp 65001 | Out-Null
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
java "-Dfile.encoding=UTF-8" -cp $cp Client -ORBInitialPort 1050 -ORBInitialHost localhost