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
