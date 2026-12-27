// L'ordre de dessin des boites : celles de derriere d'abord, pour que celles de devant les cachent.
#pragma once

#include "Objet.h"

namespace poste {

	// Remplit 'ordre' avec les indices des boites, de la plus cachee a la plus visible depuis 'oeil'.
	void TrierBoites(const NkVector<BoitePlacee> &boites, const math::NkVec3f &oeil, NkVector<usize> &ordre);

} // namespace poste
