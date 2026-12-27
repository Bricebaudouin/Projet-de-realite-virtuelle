#include "Tete.h"

#include "NKMath/NkFunctions.h"

namespace poste {

	using math::NkVec3f;

	void Tete::ReglerEcart(float32 ecart) {
		mEcart = ecart < kEcartMin ? kEcartMin : (ecart > kEcartMax ? kEcartMax : ecart);
	}

	bool Tete::Localiser(xr::NkXrSession *session, xr::NkXrTime instant,
						 xr::NkXrView (&yeux)[xr::NK_XR_EYE_COUNT]) const {
		const xr::NkXrSpace sol(xr::NkXrSpaceType::NK_XR_SPACE_STAGE);
		if (!session->LocateViews(sol, instant, yeux)) return false;
		// Le centre de la tete est au milieu des deux yeux donnes par la session.
		// Chaque oeil est ensuite remis a une moitie d'ecart, du cote gauche puis du cote droit.
		const NkVec3f centre = (yeux[0].position + yeux[1].position) * 0.5f;
		const NkVec3f droite = yeux[0].orientation * NkVec3f(1.f, 0.f, 0.f);
		yeux[0].position = centre - droite * (mEcart * 0.5f);
		yeux[1].position = centre + droite * (mEcart * 0.5f);
		return true;
	}

	float32 AngleEntre(const xr::NkXrView &a, const xr::NkXrView &b) {
		const NkVec3f devant(0.f, 0.f, -1.f);
		// Entre deux vecteurs de longueur 1, la corde vaut 2 sin(angle / 2).
		// C'est plus precis qu'un arc cosinus quand l'angle est tres petit.
		const float32 corde = (a.orientation * devant).Distance(b.orientation * devant);
		const float32 demi = corde * 0.5f;
		return 2.f * math::NkAsin(demi > 1.f ? 1.f : demi) * 57.29578f;
	}

} // namespace poste
