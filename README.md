# Le poste de travail qui ménage le dos (VR-12)

Une copie à l'échelle 1 d'un vrai petit bureau, en réalité virtuelle, pour une personne qui travaille assise toute la journée.
On règle la hauteur de la chaise, du bureau et de l'écran au centimètre. Un panneau montre la distance et l'angle entre les yeux et l'écran, et dit ce qui sort des valeurs conseillées.
Tout marche dans le simulateur NKXR, sans casque.

## Construire et lancer

1. Poser le kit R3D 1.1.0 dans `Kits/R3D` (le fichier `Kits/R3D/R3D.jenga` doit exister). Le kit n'est pas dans le dépôt.
2. Depuis la racine du projet :

```text
jenga build --config Release
.\Build\Bin\Release-Windows\Poste\Poste.exe
```

Le programme lit ses données dans les dossiers `jalon-1`, `jalon-2`, `jalon-3` et `jalon-5` : il faut le lancer depuis la racine.

Pour changer d'API graphique : `$env:NK_GFX_BACKEND="opengl"` (ou `vulkan`, `dx11`, `dx12`) avant de lancer.

## Les touches

| Touche | Effet |
|---|---|
| souris | tourner la tête |
| Z Q S D | marcher (simulateur) |
| T | aller à l'endroit du sol visé |
| F | s'asseoir à la place de travail |
| X, B | pivoter de 30° |
| G | prendre l'objet visé, puis le poser |
| V | tourner de 15° l'objet tenu |
| 1, 2 | chaise : descendre, monter de 1 cm |
| 3, 4 | bureau : descendre, monter de 1 cm |
| 5, 6 | écran : descendre, monter de 1 cm |
| 7, 8 | reculer, avancer l'heure de 30 minutes |
| +, - | écart entre les yeux, de 1 mm |
| R | déplacer la règle d'un mètre |
| M | couper ou remettre le son |
| F5, F9 | sauvegarder, reprendre |
| Échap | quitter |

Les chiffres sont ceux de la rangée du haut du clavier.

## Les options

| Option | Effet |
|---|---|
| `--verifier` | lance les contrôles sans ouvrir de fenêtre ; le résultat est dans `logs/app.log` |
| `--images N` | s'arrête après N images |
| `--mesure NOM` | ajoute le temps d'image à un fichier, sous ce nom |
| `--fichier CHEMIN` | ce fichier (par défaut `jalon-1/temps_image.csv`) |
| `--sans-prediction` | prend la pose du moment au lieu de la pose prédite |
| `--un-oeil`, `--sans-optimisation` | pour les mesures du jalon 4 |
| `--ecart MM`, `--heure H`, `--regle N` | valeurs de départ |
| `--reprendre` | relit la sauvegarde au démarrage |

## Où trouver quoi

| Dossier | Contenu |
|---|---|
| [jalon-1](jalon-1/README.md) | les cotes de la pièce, les photos, le temps d'image |
| [jalon-2](jalon-2/README.md) | les objets, la prise et le déplacement |
| [jalon-3](jalon-3/README.md) | le panneau, les valeurs conseillées, la lumière et les sons |
| [jalon-4](jalon-4/README.md) | le coût de la stéréo et l'optimisation |
| [jalon-5](jalon-5/README.md) | la sauvegarde |
| [jalon-6](jalon-6/README.md) | le paquet, l'essai, la vidéo et le rapport |
| `src/` | le code, commun à tous les jalons |

Autres documents : [la pièce](docs/PIECE.md), [les décisions](DECISIONS.md), [les mesures](MESURES.md), [l'essai](docs/ESSAI.md), [le rapport](RAPPORT.md), [l'équipe](EQUIPE.md), [les crédits](CREDITS.md).

## Ce qui reste limité

- Les tailles de la chaise (sauf l'assise), de la souris, du cahier, de l'enceinte et du boîtier sont estimées sur les photos. Chaque fichier de `jalon-2/objets` le dit.
- Le lit, l'armoire, la seconde table et le passage en bois ne sont pas mesurés, donc pas représentés.
- Les objets n'ont pas d'ombre portée.
- La prise à la manette est écrite mais n'a pas été essayée avec un vrai casque.
