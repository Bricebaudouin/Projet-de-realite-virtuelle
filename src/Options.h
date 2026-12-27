// Les options de la ligne de commande.
#pragma once

#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"

namespace poste {

	using namespace nkentseu;

	struct Options {
		NkString piece = "jalon-1/piece.txt";
		NkString machine;	 // --mesure NOM : enregistre le temps d'image sous ce nom
		NkString fichier = "jalon-1/temps_image.csv"; // --fichier : ou l'enregistrer
		uint64 images = 0;	 // --images N : s'arrete apres N images (0 : jamais)
		uint64 regle = 0;	 // --regle N : l'endroit de la regle au depart
		float32 ecartMm = 63.f; // --ecart MM : entre les yeux
		float32 heure = -1.f;	// --heure H : au depart (sinon celle de jalon-3/lumiere.txt)
		bool prediction = true;		// --sans-prediction : la pose du moment
		bool deuxYeux = true;		// --un-oeil : pour mesurer ce que coute le deuxieme
		bool optimisation = true;	// --sans-optimisation : tout refaire pour chaque oeil (voir jalon-4)
		bool reprendre = false;		// --reprendre : relit la sauvegarde au depart
		bool verifier = false;		// --verifier : les controles, sans fenetre
	};

	// Faux si une option est inconnue ou si sa valeur est incorrecte ; 'erreur' dit laquelle.
	bool LireOptions(const NkVector<NkString> &args, Options &o, NkString &erreur);

} // namespace poste
