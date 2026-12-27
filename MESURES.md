
v# Les mesures

Les tableaux se remplissent avec des valeurs lues sur de vraies machines : celles de l'équipe, et PC-genie, le PC d'un camarade. Une case vide est une mesure pas encore faite.

## Les machines

| Membre | Ordinateur | Processeur | Carte graphique | API |
|---|---|---|---|---|
| Baudouin | | | | |
| Vivien | | | | |
| PC-genie (un camarade d'une autre équipe) | Dell Latitude 5580 | Intel Core i7-7820HQ, 2,90 GHz | NVIDIA GeForce 940MX (utilisée) ; Intel HD Graphics 630 aussi présente | Vulkan |

## Jalon 1 : le temps d'image et la prédiction

Commandes, à lancer en bougeant la tête avec la souris de la même façon les deux fois :

```text
.\Build\Bin\Release-Windows\Poste\Poste.exe --images 1500 --mesure NOM
.\Build\Bin\Release-Windows\Poste\Poste.exe --images 1500 --mesure NOM --sans-prediction
```

Les résultats s'ajoutent à `jalon-1/temps_image.csv`. À 72 images par seconde, une image dispose de 13,9 ms.
Le calcul est le temps passé par le programme avant d'envoyer l'image. L'intervalle est le temps entre deux images, attente comprise. L'angle est l'écart entre la pose prédite et la pose du moment.

| Membre | Prédiction | Calcul moyen (ms) | Calcul pire (ms) | Intervalle moyen (ms) | Angle moyen (°) | Angle pire (°) |
|---|---|---|---|---|---|---|
| Baudouin | oui | | | | | |
| Baudouin | non | | | | | |
| Vivien | oui | | | | | |
| Vivien | non | | | | | |

## Jalon 1 : les cotes dans la scène

`Poste.exe --verifier` compare chaque cote à la scène construite. À confirmer à l'œil avec la règle d'un mètre (touche R).

| Cote | Réel (cm) | Lu avec la règle (cm) | Écart (cm) |
|---|---|---|---|
| hauteur de la porte | 190 | | |
| largeur de la porte | 90 | | |
| bas de la fenêtre | 100 | | |
| hauteur de la fenêtre | 80 | | |

## Jalon 4 : la stéréo et l'optimisation

`jalon-4\mesurer.bat NOM` lance trois fois chaque série et remplit `jalon-4/mesures.csv`. Reporter ici la moyenne des trois temps de calcul.

| Machine | Un œil, sans optimisation (ms) | Deux yeux, sans optimisation (ms) | Un œil, optimisé (ms) | Deux yeux, optimisé (ms) |
|---|---|---|---|---|
| Baudouin | | | | |
| Vivien | | | | |
| PC-genie | 14,089 | 26,274 | 3,589 | 4,054 |

PC-genie est l'ordinateur d'un camarade d'une autre équipe. Mesures du 27/12/2026, en Vulkan, 570 images par passage. Le détail :

| Yeux | Optimisation | Calcul moyen (ms) | Calcul pire (ms) | Intervalle moyen (ms) | Intervalle pire (ms) |
|---|---|---|---|---|---|
| un œil | non | 14,089 | 215,063 | 22,503 | 222,202 |
| un œil | oui | 3,589 | 32,603 | 16,708 | 50,260 |
| deux yeux | non | 26,274 | 112,565 | 35,937 | 562,547 |
| deux yeux | oui | 4,054 | 13,549 | 16,702 | 53,160 |

Les moyennes portent sur les trois passages. Les pires valeurs sont les plus hautes des trois.

- Sur ce PC, le deuxième œil coûte 12,186 ms de calcul sans l'optimisation, et 0,465 ms avec.
- Pour deux yeux, l'optimisation fait passer le calcul de 26,274 à 4,054 ms, et l'intervalle de 35,937 à 16,702 ms, soit environ 60 images par seconde.
- Quelques images sont bien plus lentes que la moyenne. La pire a pris 562,547 ms (deux yeux, sans optimisation, deuxième passage). La cause n'a pas été cherchée.

## Les API graphiques

| Membre | vulkan | opengl | dx11 | dx12 |
|---|---|---|---|---|
| Baudouin | | | | |
| Vivien | | | | |