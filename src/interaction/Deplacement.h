// Le deplacement : la teleportation, choisie parce qu'elle ne fait pas glisser l'image
// devant une personne assise (voir DECISIONS.md).
//
// La tete suivie par le casque ne change pas. C'est l'espace du casque que l'on pose
// ailleurs dans la piece, comme si l'on deplacait le tapis sous les pieds de la personne.
#pragma once

#include "NKXR/NKXR.h"

#include "../piece/Objet.h"
#include "../piece/Piece.h"

namespace poste {

	class Deplacement {
		public:
			// Du repere du casque au repere de la piece.
			void Appliquer(xr::NkXrView &vue) const;

			// Met la tete au-dessus du point du sol. 'tete' : sa position dans le repere du casque.
			void AllerA(const math::NkVec3f &point, const math::NkVec3f &tete);

			// Met la tete a sa place de travail, au-dessus de la chaise et tournee comme elle.
			void Asseoir(const Objet &chaise, const math::NkVec3f &tete);

			// Tourne sur place d'un coup, sans animation.
			void Pivoter(float32 angle, const math::NkVec3f &tete);

			// Assis, les yeux montent et descendent avec la chaise.
			void SuivreChaise(const Objet &chaise) { mDecalage.y = mAssis ? chaise.montee : 0.f; }
			bool Assis() const { return mAssis; }

		private:
			math::NkVec3f mDecalage;
			float32 mAngle = 0.f;
			bool mAssis = false;
	};

	// Peut-on se tenir a ce point du sol ? Il faut 25 cm libres avec les murs et les meubles.
	bool PlaceLibre(const math::NkVec3f &point, const Cotes &cotes, const NkVector<BoitePlacee> &boites);

} // namespace poste
