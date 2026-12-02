# Techno Stationery

Catalogue en ligne et espace d’administration pour **Techno Stationery**. Les visiteurs peuvent découvrir les produits, parcourir le catalogue et contacter la marque. Les administrateurs gèrent les produits, les catégories, les marques et les photos depuis une interface protégée.

> Le projet est une vitrine : il ne propose pas de panier ni de paiement en ligne.

## Fonctionnalités

- **Catalogue public** : recherche, filtres par catégorie, marque, prix et disponibilité, tri et pagination.
- **Fiches produit** : description, caractéristiques, prix, disponibilité et photos.
- **Contact direct** : les visiteurs peuvent contacter la marque au sujet des produits.
- **Administration** : connexion administrateur, gestion du catalogue et du profil, téléversement de photos.
- **API REST** : données JSON, routes publiques pour le catalogue et routes d’administration protégées par JWT.

## Stack technique

| Partie | Technologies |
| --- | --- |
| Interface | React 19, React Router 7, Vite 8 |
| Styles | Tailwind CSS 4 |
| API | Node.js, Express 5 |
| Base de données | PostgreSQL, Prisma 6 |
| Authentification | JWT et bcrypt |
| Images | Cloudinary |
| Qualité | Oxlint, tests Node.js intégrés |

## Architecture

```text
Navigateur
└── frontend/       React, Vite et Tailwind CSS
        │ API REST / JSON
        ▼
└── backend/        Express, authentification JWT et Prisma
        │
        ├── PostgreSQL   produits, catégories, marques et comptes admin
        └── Cloudinary   stockage des images produit
```

Le frontend communique avec le backend via l’API ; seul le backend accède à la base de données. Les prix sont enregistrés en dinars algériens (DA). Les images produit sont stockées sur Cloudinary, pas sur le disque du serveur.

## Démarrage local

### Prérequis

- Node.js et npm
- Une base PostgreSQL accessible
- Un compte Cloudinary pour activer le téléversement des images

### 1. Configurer le backend

```bash
cp backend/.env.example backend/.env
```

Dans `backend/.env`, renseignez au minimum `DATABASE_URL` et `JWT_SECRET`. Le secret JWT doit contenir au moins 32 octets. Définissez également `ADMIN_EMAIL` et `ADMIN_PASSWORD` pour créer le compte administrateur avec les données de démonstration. Configurez les variables `CLOUDINARY_*` pour gérer les photos et adaptez `CORS_ORIGIN` si nécessaire.

```bash
cd backend
npm install
npm run db:generate
npm run db:deploy
npm run db:seed
npm run dev
```

L’API est alors disponible sur `http://localhost:3000`.

### 2. Démarrer le frontend

Dans un second terminal, à la racine du dépôt :

```bash
cd frontend
npm install
```

Créez `frontend/.env` et définissez l’adresse de l’API :

```dotenv
VITE_API_URL=http://localhost:3000/api
```

Puis lancez l’application :

```bash
npm run dev
```

Vite affiche l’adresse locale à ouvrir dans le navigateur (généralement `http://localhost:5173`). Les variables `VITE_*` sont incluses dans le frontend : n’y mettez jamais de secret.

## Scripts utiles

À lancer depuis le dossier concerné :

| Dossier | Commande | Description |
| --- | --- | --- |
| `frontend/` | `npm run dev` | Démarre Vite en mode développement |
| `frontend/` | `npm run build` | Génère la version de production dans `dist/` |
| `frontend/` | `npm run lint` | Vérifie le code frontend avec Oxlint |
| `frontend/` | `npm run preview` | Prévisualise le build de production |
| `backend/` | `npm run dev` | Démarre l’API avec rechargement en développement |
| `backend/` | `npm test` | Lance les tests backend |
| `backend/` | `npm run db:deploy` | Applique les migrations existantes |
| `backend/` | `npm run db:seed` | Insère ou met à jour les données de démonstration et le compte admin |

## Documentation

- [Contrat de l’API](docs/API.md)
- [Architecture et modèle de données](docs/ARCHITECTURE.md)
- [Guide de déploiement](docs/DEPLOYMENT.md)
- [Présentation détaillée du projet](docs/PROJECT.md)

## Périmètre

Ce projet est développé comme une vitrine de catalogue et un espace de gestion pour la marque. Le panier, les paiements en ligne, les comptes clients et les avis ne font pas partie du périmètre actuel.
