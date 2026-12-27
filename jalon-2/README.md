# Jalon 2 : les objets et le déplacement

| Fichier | Rôle |
|---|---|
| `objets.txt` | la liste des objets à charger |
| `objets/*.txt` | un fichier par objet : sa place et ses boîtes, en cm |

Sept objets : le bureau, la chaise, l'ordinateur, la souris, le cahier, l'enceinte et le boîtier. `place` se compte depuis le centre de la pièce, ou depuis le centre du support si l'objet est `sur` un autre.

Le code : `src/piece/Objet.cpp` (la lecture), `src/interaction/Saisie.cpp` (viser, prendre, poser), `src/interaction/Deplacement.cpp` (la téléportation), `src/piece/Tri.cpp` (l'ordre de dessin).

**À essayer :** viser la souris, G, tourner la tête, G. Viser le sol, T. Puis F pour revenir s'asseoir.

**À faire :** mesurer les tailles marquées « estimées » et corriger les fichiers.
