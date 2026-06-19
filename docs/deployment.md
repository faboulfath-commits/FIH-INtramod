# Déploiement

## Local

1. Installer les dépendances système : SQLite et libcurl.
2. Construire avec `make`.
3. Initialiser la base locale avec `./app init`.
4. Lancer les commandes `./app add` et `./app list`.

## Production

- Utiliser Supabase ou MongoDB pour la base de production.
- Ajouter une couche de synchronisation entre SQLite local et la base cloud.
- Implémenter l’appel IA en respectant les clés et l’URL stockées dans les variables d’environnement.

## Déploiement public

- Web : Vercel (front-end ou API Gateway vers backend C).
- Mobile : Expo pour l’interface mobile.
- Desktop : Itch.io pour distribution de l’application complète.

## CI / GitHub

- Mettre en place une action GitHub qui :
  - installe les dépendances
  - compile le projet
  - exécute les tests unitaires
  - vérifie que `README.md` existe
