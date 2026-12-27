// Les mesures de confort du poste, comparees aux valeurs conseillees lues dans un fichier.
#pragma once

#include "../piece/Objet.h"
#include "../piece/Piece.h"

namespace poste {

	struct Recommandations {
		float32 distanceMin = 0.f, distanceMax = 0.f; // de l'oeil a l'ecran, en metres
		float32 toleranceHaut = 0.f;				  // entre le haut de l'ecran et les yeux, en metres
		float32 distanceFenetre = 0.f;				  // de l'ecran a la fenetre, en metres
		float32 toleranceFenetre = 0.f;				  // autour de l'angle droit, en degres
	};

	bool LireRecommandations(const char *chemin, Recommandations &r, NkString &erreur);

	struct Ecran {
		math::NkVec3f centre, normale; // la normale sort de l'ecran, vers la personne
		float32 haut = 0.f;			   // hauteur de son bord superieur
	};
	// Lit la place de l'ecran dans l'objet « ordinateur » (sa derniere boite est la dalle).
	bool TrouverEcran(const NkVector<Objet> &objets, Ecran &ecran);

	enum class Fenetre { DeCote, DansLeDos, EnFace };

	struct Confort {
		float32 distance = 0.f;		 // des yeux au centre de l'ecran, en metres
		float32 angleRegard = 0.f;	 // degres sous l'horizontale, vers le centre de l'ecran
		float32 ecranSousYeux = 0.f; // metres ; negatif si l'ecran depasse les yeux
		float32 ecranFenetre = 0.f;	 // metres
		Fenetre fenetre = Fenetre::DeCote;
		bool distanceOk = false, hauteurOk = false, fenetreOk = false;

		bool ToutVaBien() const { return distanceOk && hauteurOk && fenetreOk; }
	};

	// 'yeux' : le milieu des deux yeux, donne par la tete suivie.
	Confort Evaluer(const math::NkVec3f &yeux, const Ecran &ecran, const Cotes &cotes, const Recommandations &r);

} // namespace poste
