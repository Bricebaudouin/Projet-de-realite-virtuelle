// Les hauteurs reglables, au centimetre, et la sauvegarde du poste.
#pragma once

#include "../piece/Lumiere.h"
#include "../piece/Objet.h"

namespace poste {

	enum class Hauteur { Chaise, Bureau, Ecran };

	// La hauteur actuelle, en metres : l'assise, le dessus du bureau ou le bord haut de l'ecran.
	float32 LireHauteur(const NkVector<Objet> &objets, Hauteur h);

	// Monte ou descend de 'cm' centimetres. Faux si la limite est atteinte.
	bool Regler(NkVector<Objet> &objets, Hauteur h, int32 cm);

	// Ecrit les places, les hauteurs, l'heure et l'ecart des yeux.
	bool Enregistrer(const char *chemin, const NkVector<Objet> &objets, float32 heure, float32 ecart);

	// Relit une sauvegarde. En cas d'erreur, rien n'est change.
	bool Reprendre(const char *chemin, NkVector<Objet> &objets, float32 &heure, float32 &ecart, NkString &erreur);

} // namespace poste
