# Les décisions

Chaque choix, avec sa raison et ce qui a été écarté.

## Se déplacer par téléportation
La personne est assise. Si l'image glissait, ses yeux verraient un mouvement que son corps ne sent pas, et cela peut donner la nausée. La téléportation change de place d'un coup, et le pivot se fait par pas de 30°.
Écarté : le glissement continu au joystick. Il reste possible dans le simulateur avec Z Q S D, pour se placer pendant les essais.

## Dessiner avec le rendu 2D du kit et projeter nous-mêmes
Chaque face est passée dans le repère de l'œil, coupée aux bords de son champ de vision, puis projetée. On voit ainsi exactement où entre l'écart entre les yeux.
Le prix : il n'y a pas de tampon de profondeur, donc il faut trier les objets (`src/piece/Tri.cpp`).
Écarté : le rendu 3D du kit, qui aurait donné des ombres mais caché ce calcul.

## Décrire les objets avec des boîtes dans des fichiers texte
Une cote se corrige en changeant un nombre, sans recompiler. Quand le bureau monte, ses pieds s'allongent et les objets posés dessus suivent.
Écarté : des modèles 3D téléchargés, plus jolis mais pas à la taille des vrais objets.

## Lire les valeurs conseillées dans un fichier
Elles viennent de l'INRS et la source est écrite à côté, dans `jalon-3/recommandations.txt`. L'INRS ne donne pas de marge pour deux d'entre elles. On a pris 5 cm pour le haut de l'écran et 30° pour l'angle avec la fenêtre.

## Lire toutes les données au même endroit que leur jalon
Un dossier par jalon contient ce que ce jalon a ajouté. Le code reste dans `src/`, parce que chaque jalon complète le programme du précédent.

## Placer le son par la balance et la distance
Le modèle de tête du kit 1.1.0 (`GenerateSyntheticHrtf`) a été essayé : il sortait le même son des deux côtés. La balance simple donne bien un son plus fort du côté de l'ordinateur.
