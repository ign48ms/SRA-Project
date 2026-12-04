# Composant CORBA du catalogue

Ce composant Java 8 expose les produits de l'API REST comme un service CORBA.
Les commandes ci-dessous sont à lancer dans Windows PowerShell depuis la racine
du dépôt. Gardez les terminaux du backend, d'orbd et du serveur ouverts.

## Prérequis

Démarrez d'abord le backend dans un terminal :

```powershell
Set-Location .\backend
npm run dev
```

## Démarrage

1. Dans un premier terminal, démarrez le service de nommage :

```powershell
Set-Location .\corba
orbd -ORBInitialPort 1050
```

2. Dans un deuxième terminal, compilez les sources générées par `idlj` et les
   classes du composant :

```powershell
Set-Location .\corba
$sources = Get-ChildItem -Recurse -Filter *.java | ForEach-Object { $_.FullName }
javac -cp "lib/gson-2.10.1.jar;." $sources
```

3. Dans ce deuxième terminal, démarrez le serveur CORBA :

```powershell
java -cp "lib/gson-2.10.1.jar;." Server -ORBInitialPort 1050 -ORBInitialHost localhost
```

4. Dans un troisième terminal, lancez le client :

```powershell
Set-Location .\corba
java -cp "lib/gson-2.10.1.jar;." Client -ORBInitialPort 1050 -ORBInitialHost localhost
```
