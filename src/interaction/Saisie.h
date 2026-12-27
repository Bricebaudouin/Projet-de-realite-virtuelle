// Viser, prendre et poser un objet. On vise avec la manette, ou avec la tete sans casque.
#pragma once

#include "../piece/Objet.h"
#include "../piece/Piece.h"

namespace poste {

	struct Rayon {
		math::NkVec3f origine, direction; // direction de longueur 1
	};

	struct Visee {
		usize objet = Objet::kSol; // kSol : aucun objet
		float32 distance = 0.f;
		math::NkVec3f point;
		bool sol = false; // le rayon touche le sol sans rencontrer d'objet
	};

	// Le premier objet, ou le point du sol ou de mur, que le rayon rencontre. 'ignore' n'est pas teste.
	Visee Viser(const Rayon &rayon, const Cotes &cotes, const NkVector<BoitePlacee> &boites, usize ignore);

	class Saisie {
		public:
			bool Tient() const { return mObjet != Objet::kSol; }
			usize Tenu() const { return mObjet; }

			void Prendre(NkVector<Objet> &objets, usize objet);
			// L'objet suit la main : un meuble glisse au sol, un petit objet flotte devant.
			void Suivre(NkVector<Objet> &objets, const Rayon &rayon, const Cotes &cotes) const;
			void Tourner15(NkVector<Objet> &objets) const;
			// Pose l'objet sur le meuble ou le sol qui est dessous. Faux si la place est prise
			// ou si l'objet depasse d'un mur : on le garde alors en main.
			bool Poser(NkVector<Objet> &objets, const Cotes &cotes);

		private:
			usize mObjet = Objet::kSol;
	};

	// Vrai si l'objet (et ce qui est pose dessus) est dans la piece et ne rentre dans aucun autre.
	bool BienPlace(const NkVector<Objet> &objets, usize objet, const Cotes &cotes);

} // namespace poste
