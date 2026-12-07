<<<<<<< HEAD
# Composant CORBA – Catalogue Techno Stationery

Service CORBA (Java 8) qui expose les produits du site comme un objet distant.

## Prérequis

- **JDK 8** (par ex. Temurin 8). `java -version` doit afficher 1.8 et les
  commandes `idlj` et `orbd` doivent exister.
- **Le backend du site doit tourner** sur http://localhost:3000 avec des
  produits en base (Node.js et PostgreSQL, voir le README à la racine) :
  `cd backend`, `npm install`, `npm run db:generate`, `npm run db:deploy`,
  `npm run db:seed`, `npm run dev`.
  Si `db:deploy` échoue, utiliser `npx prisma db push` à la place.
- Vérification : http://localhost:3000/api/products doit afficher du JSON.

## Lancement rapide (PowerShell, depuis ce dossier)

    powershell -ExecutionPolicy Bypass -File .\demo.ps1

Le script compile, ouvre deux fenêtres (orbd et serveur) puis lance le client.

## Lancement manuel (trois terminaux, depuis ce dossier)

1. Service de nommage :

       orbd -ORBInitialPort 1050

2. Compilation puis serveur (attendre « Server ready ») :

       $sources = Get-ChildItem -Recurse -Filter *.java | ForEach-Object { $_.FullName }
       javac -encoding UTF-8 -cp "lib/gson-2.10.1.jar;." $sources
       java "-Dfile.encoding=UTF-8" -cp "lib/gson-2.10.1.jar;." Server -ORBInitialPort 1050 -ORBInitialHost localhost

3. Client :

       [Console]::OutputEncoding = [System.Text.Encoding]::UTF8
       java "-Dfile.encoding=UTF-8" -cp "lib/gson-2.10.1.jar;." Client -ORBInitialPort 1050 -ORBInitialHost localhost

## Dépannage

| Message | Cause |
|---|---|
| `idlj` / `orbd` introuvable | Java 8 non installé ou absent du PATH |
| `COMM_FAILURE`, connexion refusée | orbd ou le serveur n'est pas démarré |
| `Impossible de lire l'API catalogue` | le backend ne tourne pas sur le port 3000 |
| Port 1050 occupé | fermer les anciens orbd, ou changer le port partout |

Pour arrêter : Ctrl+C dans chaque terminal (ou fermer les fenêtres).
=======
# Démonstration CORBA du catalogue

Le projet expose le catalogue REST au moyen d'un serveur CORBA Java 8. Deux
clients parlent au même service via IIOP : le client Java et un client C++ avec
omniORB. Le contrat unique est [Catalogue.idl](./Catalogue.idl).

## Prérequis

- Windows 11, PowerShell et JDK 8 (qui fournit `idlj`, `orbd`, `javac` et `java`).
- Node.js et les dépendances du backend.
- Pour compiler le client C++ : Micromamba, Visual Studio Build Tools avec la
  charge de travail **Développement Desktop en C++** et un Windows SDK.
- Le frontend n'est nécessaire que pour la page web CORBA ; les démonstrations
  Java et C++ en terminal fonctionnent sans lui.

Le backend doit être démarré pour que le serveur Java puisse lire les produits.
Si votre configuration utilise PostgreSQL local, vérifiez d'abord le service :

```powershell
Get-Service postgresql*
```

Il doit être démarré dans ce cas. Si le backend utilise une base distante, aucun
service PostgreSQL local n'est requis.

## Démonstration Java rapide

### Terminal 1 — backend

```powershell
Set-Location D:\SRA-Project\backend
npm run dev
```

### Terminal 2 — Java, Naming Service et client

```powershell
Set-Location D:\SRA-Project\corba
.\demo.ps1
```

`demo.ps1` compile les classes Java, ouvre deux fenêtres PowerShell pour
`orbd` (port 1050) et le serveur Java, puis lance le client Java dans le
terminal courant. Laissez les deux fenêtres ouvertes : elles hébergent les
services CORBA. Ne lancez pas en plus les étapes manuelles ci-dessous.

## Démarrage manuel des services Java

Utilisez cette variante si vous préférez garder chaque processus dans son
propre terminal. Le backend doit déjà tourner.

### Terminal 2 — Naming Service

```powershell
Set-Location D:\SRA-Project\corba
orbd -ORBInitialPort 1050
```

### Terminal 3 — compilation et serveur

```powershell
Set-Location D:\SRA-Project\corba
$sources = Get-ChildItem -Recurse -Filter *.java | ForEach-Object { $_.FullName }
javac -encoding UTF-8 -cp "lib/gson-2.10.1.jar;." $sources
java "-Dfile.encoding=UTF-8" -cp "lib/gson-2.10.1.jar;." Server -ORBInitialPort 1050 -ORBInitialHost localhost
```

### Terminal 4 — client Java

```powershell
Set-Location D:\SRA-Project\corba
chcp 65001
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
Clear-Host
java "-Dfile.encoding=UTF-8" -cp "lib/gson-2.10.1.jar;." Client -ORBInitialPort 1050 -ORBInitialHost localhost
```

## Démonstration des deux clients

Pour comparer les langages, démarrez le backend puis lancez `.\demo.ps1`. Une
fois le client Java terminé, gardez les fenêtres `orbd` et serveur ouvertes et
lancez dans `D:\SRA-Project\corba` :

```powershell
.\demo-cpp.ps1
```

Ce script génère les stubs C++ depuis le même IDL, compile le client et lance sa
démonstration. Il **ne redémarre pas** `orbd` ou le serveur Java : il réutilise
ceux lancés par `demo.ps1`. Les appels des deux clients apparaissent ainsi dans
la console du même serveur Java.

Si vous voulez uniquement essayer le client C++, démarrez le backend,
`orbd` et le serveur Java avec la procédure manuelle, puis exécutez
`.\demo-cpp.ps1`. Le client C++ appelle le serveur CORBA ; il ne contacte pas
directement l'API REST.

## Page web CORBA (développement local)

La page `http://localhost:5173/demo-corba` affiche le catalogue renvoyé par le
service CORBA. Le navigateur envoie une requête HTTP à Vite, qui la relaie à la
passerelle Java sur le port 8081. Cette passerelle est un client CORBA distinct :
elle résout `CatalogueService` dans le Naming Service et effectue les appels
IIOP. Le servant Java récupère ensuite les produits depuis le backend existant.

Démarrez les quatre processus dans cet ordre :

### Terminal 1 — backend

```powershell
Set-Location D:\SRA-Project\backend
npm run dev
```

### Terminal 2 — Naming Service et serveur Java

```powershell
Set-Location D:\SRA-Project\corba
.\demo.ps1
```

Laissez ouvertes les fenêtres `orbd` et serveur Java créées par le script.
Le client Java lancé par `demo.ps1` peut terminer normalement.

### Terminal 3 — passerelle HTTP vers CORBA

```powershell
Set-Location D:\SRA-Project\corba
chcp 65001
java "-Dfile.encoding=UTF-8" -cp "lib/gson-2.10.1.jar;." CorbaHttpGateway -ORBInitialPort 1050 -ORBInitialHost localhost
```

Attendez le message `Passerelle HTTP prête sur http://localhost:8081/corba-api/products`.
Laissez ce processus actif pendant la navigation.

### Terminal 4 — frontend

```powershell
Set-Location D:\SRA-Project\frontend
npm run dev
```

Ouvrez `http://localhost:5173/demo-corba`. La recherche « règle » doit afficher
deux produits. Le proxy `/corba-api` vers `localhost:8081` est configuré dans
Vite pour le développement local : le navigateur reste sur la même origine et
n'a pas besoin d'activer CORS sur la passerelle.

Cette page est volontairement en lecture seule. Le contrat CORBA ne transporte
pas d'images, et `setStock` est un remplacement en mémoire pour la démonstration,
pas une modification persistante du catalogue. Le proxy Vite ne configure pas
la production ; un déploiement réel devra fournir un reverse proxy vers la
passerelle ou une intégration adaptée à l'hébergement.

## Installation locale d'omniORB pour le client C++

`omniidl` est le compilateur IDL d'omniORB. Son exécutable dépend de Python, mais
le client généré et compilé est bien en C++. L'environnement `.toolchain` est
local à `cpp-client` et ne correspond pas à un client Python.

Depuis `D:\SRA-Project\corba\cpp-client` :

```powershell
micromamba create -y -p .toolchain -c conda-forge omniorb=4.3.5
micromamba install -y -p .toolchain -c conda-forge python=3.12 omniorb=4.3.5
.\.toolchain\Library\bin\omniidl.exe -u
```

La deuxième commande fixe Python à 3.12 et sélectionne la version omniORB
correspondante. Le dossier `.toolchain` est ignoré par Git.

## Générer et lancer le client C++ manuellement

`demo-cpp.ps1` automatise ces étapes. Elles peuvent aussi être faites séparément.
Depuis le dossier `D:\SRA-Project\corba\cpp-client`, générez les stubs :

```powershell
.\generate_stubs.ps1
Get-ChildItem .\generated
```

Les fichiers générés sont `Catalogue.hh` et `CatalogueSK.cc`. Ils proviennent
de `..\Catalogue.idl` et ne doivent pas être édités manuellement.

Pour compiler avec MSVC et omniORB :

```powershell
$clientDirectory = (Get-Location).Path
$toolchainDirectory = (Resolve-Path .\.toolchain).Path
$buildDirectory = Join-Path $clientDirectory 'build'
New-Item -ItemType Directory -Force -Path $buildDirectory | Out-Null
$vswhere = 'C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe'
$vsInstallation = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$vcvars = Join-Path $vsInstallation 'VC\Auxiliary\Build\vcvars64.bat'
$compile = 'call "{0}" >nul && set "INCLUDE={1}\Library\include;!INCLUDE!" && set "LIB={1}\Library\lib;!LIB!" && set "PATH={1}\Library\bin;!PATH!" && cd /d "{2}" && cl /nologo /std:c++14 /utf-8 /EHsc /MD /D__WIN32__ /D__x86__ /I "{3}\generated" "{3}\client.cpp" "{3}\generated\CatalogueSK.cc" /Fe:catalogue-client.exe /link omniORB4_rt.lib omniDynamic4_rt.lib COS4_rt.lib omnithread_rt.lib'
$compile = $compile -f $vcvars, $toolchainDirectory, $buildDirectory, $clientDirectory
& $env:ComSpec /v:on /c $compile
if ($LASTEXITCODE -ne 0) {
    throw "La compilation C++ a échoué (code $LASTEXITCODE)."
}
$env:PATH = "$toolchainDirectory\Library\bin;$env:PATH"
chcp 65001 | Out-Null
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
.\build\catalogue-client.exe
```

## Commandes client

Le client C++ utilise `demo` par défaut. Après l'avoir compilé, les commandes
suivantes s'exécutent depuis `corba\cpp-client` :

```powershell
.\build\catalogue-client.exe --help
.\build\catalogue-client.exe list
.\build\catalogue-client.exe get 1
.\build\catalogue-client.exe get 9999
.\build\catalogue-client.exe search "règle"
.\build\catalogue-client.exe set-stock 1 false
.\build\catalogue-client.exe --host localhost --port 1050 --name CatalogueService list
```

La démo complète affiche les cinq premiers produits, teste les identifiants 1 et
9999, cherche `règle`, puis désactive et restaure le stock du produit 1. Le
changement de stock reste en mémoire dans le serveur ; il n'est pas écrit dans
l'API ni dans la base. Le client affiche aussi le repository ID, le début de
l'IOR, la durée de chaque appel et le nombre d'appels distants.

## Résultat attendu

Le contenu des produits dépend des données disponibles. La recherche de
`règle` renvoie actuellement deux produits. Les deux clients doivent obtenir le
même catalogue, le même produit 1 et le même message pour l'identifiant 9999.
Le client C++ confirme aussi le transfert UTF-8 de « Équerre » et « règle ».

Extrait du résultat Java :

```text
=== Test de modification du stock en mémoire ===
Stock du produit 1 après désactivation : non
Stock du produit 1 restauré à oui.
Modification du produit 9999 : Produit introuvable (id : 9999).
```

Extrait du résultat C++ :

```text
Client : C++ / omniORB 4.3.5
Service : serveur Java
Repository ID : IDL:catalogue/CatalogueService:1.0
...
Verification du texte accentue « Équerre » : OK
...
Recherche de « règle » (2 resultat(s))
...
Stock du produit 1 apres desactivation : non
Stock du produit 1 restaure a oui.
Modification du produit 9999 : Produit introuvable (id : 9999).
Nombre d'appels CORBA distants : 11
```

Le serveur Java affiche une ligne horodatée à chaque opération reçue, qu'elle
vienne du client Java ou du client C++ :

```text
[12:00:01] listProducts() appelé
[12:00:02] getProduct(1) appelé
[12:00:03] getProduct(9999) appelé
[12:00:04] searchProducts("règle") appelé
[12:00:05] setStock(1, false) appelé
```

## Dépannage

| Problème | À vérifier |
| --- | --- |
| Backend inaccessible ou liste vide | Le backend tourne sur le port 3000 et sa base de données est disponible. |
| `omniidl` introuvable | `.toolchain` existe dans `cpp-client`, ou omniORB est dans le `PATH`. |
| `vswhere.exe` ou `cl` introuvable | Visual Studio Build Tools et la charge de travail C++ sont installés. |
| Échec de connexion au Naming Service | `orbd` tourne sur le port 1050 ; ne démarrez pas plusieurs instances. |
| Le service CORBA n'est pas résolu | Le serveur Java est démarré et reste ouvert dans son terminal. |
| Accents illisibles | Gardez le code UTF-8 activé ; les scripts configurent la sortie PowerShell et Java. |

## Comment l'interopérabilité fonctionne

L'IDL décrit le contrat indépendamment du langage. `idlj` génère le squelette
Java implémenté par le servant, et `omniidl` génère le stub C++ du client. Chaque
client résout `CatalogueService` dans le Naming Service, obtient sa référence
CORBA (IOR), puis invoque les opérations à distance sur IIOP. Les deux langages
utilisent donc le même protocole et le même contrat.
>>>>>>> corba-demo
