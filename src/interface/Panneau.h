// Le panneau d'information : du texte dessine dans la piece, sur le mur au-dessus de l'ordinateur.
#pragma once

#include "Conseils.h"
#include "../piece/Dessin.h"

namespace poste {

	class Panneau {
		public:
			// Le panneau est centre en x sur 'centre', a plat sur le mur de l'ecran.
			explicit Panneau(const math::NkVec3f &centre) : mCentre(centre) {}

			struct Ligne {
				NkString texte; // majuscules sans accent, chiffres et : . , - + / % '
				math::NkVec4f couleur;
			};

			// Refait les faces du panneau, seulement si une ligne a change. Le texte est fait de petits rectangles : il reste net de pres.
			void Ecrire(const NkVector<Ligne> &lignes);
			const NkVector<Face> &Faces() const { return mFaces; }

			static constexpr int32 kColonnes = 38; // caracteres par ligne
			static constexpr float32 kPoint = 0.0045f; // un point de lettre, en metres

		private:
			math::NkVec3f mCentre;
			NkVector<Ligne> mLignes;
			NkVector<Face> mFaces;
	};

	struct EtatPoste {
		float32 chaise, bureau, ecran; // hauteurs en metres : assise, dessus, bord haut
		float32 ecart;				   // entre les yeux, en metres
		float32 heure;
		bool soleil; // il entre par la fenetre
		NkString message;
	};
	NkVector<Panneau::Ligne> Rediger(const Confort &confort, const Recommandations &r, const EtatPoste &etat);

} // namespace poste
