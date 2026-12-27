// La lumiere du jour : la direction du soleil selon l'heure et ce qu'elle fait dans la piece.
#pragma once

#include "Objet.h"
#include "Piece.h"

namespace poste {

	struct Lumiere {
		float32 heure = 9.f;		// heure solaire, de 0 a 24
		float32 latitude = 0.f;		// degres
		float32 declinaison = 0.f;	// degres : la hauteur du soleil a midi change avec la saison
		math::NkVec3f versSoleil;	// longueur 1
		float32 jour = 0.f;			// 0 la nuit, 1 en plein jour

		// A appeler apres chaque changement d'heure.
		void Calculer();
		// Le soleil passe-t-il par la fenetre ? Elle s'ouvre vers +Z.
		bool EntreParFenetre() const { return versSoleil.y > 0.f && versSoleil.z > 0.05f; }
	};

	bool LireLumiere(const char *chemin, Lumiere &lumiere, NkString &erreur);

	// La couleur d'une face : lumiere de la lampe partout, plus celle qui vient de la fenetre.
	math::NkVec4f Eclairer(const math::NkVec4f &couleur, const math::NkVec3f &point, const math::NkVec3f &normale,
						   const Cotes &cotes, const Lumiere &lumiere);

	// La tache de soleil : la fenetre projetee sur le sol et les murs, coupee a leurs bords.
	struct Tache {
		static constexpr int32 kMax = 8;
		math::NkVec3f points[kMax];
		int32 nombre = 0;
	};
	void ProjeterSoleil(const Cotes &cotes, const Lumiere &lumiere, NkVector<Tache> &taches);

} // namespace poste
