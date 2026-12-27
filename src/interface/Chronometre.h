// Le temps d'image : mesure chaque image, puis resume la serie.
#pragma once

#include "NKContainers/String/NkString.h"

namespace poste {

	using namespace nkentseu;

	// Dans quelles conditions la serie a ete prise.
	struct Essai {
		const char *machine, *api;
		bool prediction;   // la pose est demandee pour l'instant d'affichage
		int32 yeux;        // 2, ou 1 pour mesurer ce que coute le deuxieme
		bool optimisation; // l'optimisation du jalon 4
	};

	class Chronometre {
		public:
			// Les premieres images chargent les ressources : elles ne sont pas comptees.
			static constexpr uint64 kImagesIgnorees = 30;

			// calcul : preparer les deux yeux, en ms. intervalle : d'une image a la suivante, en ms.
			// anglePrediction : degres entre la pose predite et la pose du moment.
			void Ajouter(float64 calcul, float64 intervalle, float64 anglePrediction);

			NkString Resume() const;

			// Ajoute une ligne au fichier CSV (et l'en-tete si le fichier est nouveau).
			bool Enregistrer(const char *chemin, const Essai &essai) const;

		private:
			struct Serie {
				float64 somme = 0., pire = 0.;
				void Ajouter(float64 v) {
					somme += v;
					if (v > pire) pire = v;
				}
			};
			float64 Moyenne(const Serie &s) const { return mComptees == 0 ? 0. : s.somme / (float64)mComptees; }

			uint64 mVues = 0, mComptees = 0;
			Serie mCalcul, mIntervalle, mAngle;
	};

} // namespace poste
