# Jalon 4 : le coût de la stéréo et une optimisation

| Fichier | Rôle |
|---|---|
| `mesurer.bat` | lance les quatre séries, trois fois chacune |
| `mesures.csv` | les résultats (créé par `mesurer.bat`) |

**Avant :** pour chaque œil, le programme refait l'éclairage et le tri, et parcourt les centaines de rectangles du panneau même quand on ne le voit pas.
**Après :** l'éclairage et le tri sont faits une fois pour les deux yeux, et le panneau est sauté quand il est hors du champ.

Les yeux sont à 6 cm l'un de l'autre : l'ordre des objets est presque toujours le même pour les deux. À un bord, quelques pixels peuvent différer.

Le code : `Poste::Dessiner` dans `src/Poste.cpp`.

**À faire par chaque membre :** `jalon-4\mesurer.bat NOM` sur sa machine, ordinateur branché et autres programmes fermés, puis recopier les moyennes dans [MESURES.md](../MESURES.md).
