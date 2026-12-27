// La tete et les deux yeux : l'ecart entre les yeux se regle pendant l'execution.
#pragma once

#include "NKXR/NKXR.h"

namespace poste {

	using namespace nkentseu;

	class Tete {
		public:
			// En metres. 63 mm est l'ecart par defaut du simulateur du kit.
			static constexpr float32 kEcartMin = 0.054f, kEcartMax = 0.074f;

			explicit Tete(float32 ecart) { ReglerEcart(ecart); }

			// Garde l'ecart entre kEcartMin et kEcartMax.
			void ReglerEcart(float32 ecart);
			float32 Ecart() const { return mEcart; }

			// Demande la pose de la tete a l'instant donne et place les deux yeux autour de son centre.
			bool Localiser(xr::NkXrSession *session, xr::NkXrTime instant, xr::NkXrView (&yeux)[xr::NK_XR_EYE_COUNT]) const;

		private:
			float32 mEcart = 0.063f;
	};

	// L'angle, en degres, entre les directions de regard de deux vues.
	float32 AngleEntre(const xr::NkXrView &a, const xr::NkXrView &b);

} // namespace poste
