#include "Deplacement.h"

#include "NKMath/NkFunctions.h"

namespace poste {

	using math::NkVec3f;

	void Deplacement::Appliquer(xr::NkXrView &vue) const {
		vue.position = Tourner(vue.position, mAngle) + mDecalage;
		// Le quaternion d'une rotation autour de la verticale.
		const math::NkQuatf tour(0.f, math::NkSin(mAngle * 0.5f), 0.f, math::NkCos(mAngle * 0.5f));
		vue.orientation = tour * vue.orientation;
	}

	void Deplacement::AllerA(const NkVec3f &point, const NkVec3f &tete) {
		const NkVec3f t = Tourner(tete, mAngle);
		mDecalage = { point.x - t.x, 0.f, point.z - t.z };
		mAssis = false;
	}

	void Deplacement::Asseoir(const Objet &chaise, const NkVec3f &tete) {
		// Les yeux sont 2 cm devant le milieu de la chaise : avec les places de depart,
		// ils sont ainsi a 70 cm du centre de l'ecran, comme on l'a mesure.
		mAngle = chaise.rotation;
		AllerA(chaise.position + Tourner(NkVec3f(0.f, 0.f, -0.02f), chaise.rotation), tete);
		mAssis = true;
		SuivreChaise(chaise);
	}

	void Deplacement::Pivoter(float32 angle, const NkVec3f &tete) {
		const NkVec3f avant = Tourner(tete, mAngle) + mDecalage;
		mAngle += angle;
		const NkVec3f apres = Tourner(tete, mAngle) + mDecalage;
		mDecalage = mDecalage + (avant - apres); // la tete tourne sans se deplacer
	}

	bool PlaceLibre(const NkVec3f &point, const Cotes &cotes, const NkVector<BoitePlacee> &boites) {
		constexpr float32 kMarge = 0.25f;
		if (math::NkAbs(point.x) > cotes.largeur * 0.5f - kMarge) return false;
		if (math::NkAbs(point.z) > cotes.profondeur * 0.5f - kMarge) return false;
		for (usize i = 0; i < boites.Size(); ++i) {
			const NkVec3f d = point - boites[i].centre;
			if (math::NkAbs(boites[i].droite.Dot(d)) < boites[i].demi.x + kMarge &&
				math::NkAbs(boites[i].avant.Dot(d)) < boites[i].demi.z + kMarge)
				return false;
		}
		return true;
	}

} // namespace poste
