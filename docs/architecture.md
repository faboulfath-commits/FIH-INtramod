# Architecture du projet

## Modules

- `src/main.c`
  - point d’entrée CLI
  - initialise la base de données
  - ajoute et liste les notes
  - interagit avec le service IA

- `src/db.c` / `src/db.h`
  - gestion SQLite
  - création du schéma
  - insertion et lecture de données

- `src/ai.c` / `src/ai.h`
  - appel HTTP REST vers une API IA externe
  - envoi de JSON et réception de réponse JSON

- `src/json.c` / `src/json.h`
  - parsing JSON minimaliste
  - extraction de valeurs simples

- `src/util.c` / `src/util.h`
  - utilitaires portables
  - création de répertoire `data/`

## Flux de données

1. Le backend initialise SQLite local.
2. L’utilisateur ajoute ou lit des enregistrements.
3. Le backend peut interroger l’IA via REST.
4. Les réponses IA sont analysées et affichées.
