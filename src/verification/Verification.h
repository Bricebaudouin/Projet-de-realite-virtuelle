// Des controles qui tournent sans fenetre : `--verifier`. Ils ecrivent leur resultat dans le journal.
#pragma once

#include "../interface/Conseils.h"
#include "../piece/Lumiere.h"
#include "../piece/Objet.h"
#include "../piece/Piece.h"

namespace poste {

	// Vrai si tous les controles passent.
	bool Verifier(const Cotes &cotes, const NkVector<Surface> &surfaces, const NkVector<Objet> &objets,
				  const Recommandations &recommandations, const Lumiere &lumiere);

} // namespace poste
