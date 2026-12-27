# Rapport : le poste de travail qui ménage le dos

Les parties « à compléter » attendent les mesures, l'essai et les mots de l'équipe.

## 1. Le besoin
Une secrétaire travaille assise de 8 h à 17 h et a une gêne aux yeux. L'application lui montre, dans une copie d'un vrai bureau, ce que changent la hauteur de la chaise, du bureau et de l'écran, et la place de la fenêtre.

## 2. La pièce
500 × 350 × 250 cm, mesurée le 26/12/2026. Le détail est dans [docs/PIECE.md](docs/PIECE.md).

## 3. Comment marche le programme
À chaque image :
1. la session NKXR donne la pose de la tête à l'instant où l'image sera affichée ;
2. les deux yeux sont placés de part et d'autre du centre de la tête, à une moitié d'écart chacun (`Tete.cpp`) ;
3. la téléportation ajoute la place de la personne dans la pièce (`Deplacement.cpp`) ;
4. la distance, l'angle et la hauteur sont calculés entre les yeux et l'écran (`Conseils.cpp`) ;
5. les murs, le panneau, puis les objets triés sont projetés pour chaque œil (`Dessin.cpp`, `Tri.cpp`).

## 4. Ce que dit l'application du poste mesuré
Avec les cotes relevées, l'écran est à 70 cm des yeux, dans la plage conseillée. Son bord haut est 30 cm sous les yeux : il est trop bas. La fenêtre est dans le dos de la personne : elle peut se refléter dans l'écran.

## 5. Les limites
Elles sont listées à la fin du [README](README.md).
