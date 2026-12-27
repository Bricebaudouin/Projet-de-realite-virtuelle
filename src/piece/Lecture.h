// La lecture des fichiers texte du projet : une ligne = des mots separes par des espaces.
// Ce qui suit un # est un commentaire. Les lignes vides sont sautees.
#pragma once

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

namespace poste {

	using namespace nkentseu;

	struct LigneTexte {
		int32 numero = 0; // dans le fichier, a partir de 1
		NkVector<NkString> mots;

		// Lit le mot 'indice' comme un nombre. Faux s'il manque ou si ce n'est pas un nombre.
		bool Nombre(usize indice, float32 &valeur) const;

		// Le message d'erreur pour cette ligne.
		NkString Refus(const char *chemin) const;
	};

	bool LireFichier(const char *chemin, NkVector<LigneTexte> &lignes, NkString &erreur);

} // namespace poste
