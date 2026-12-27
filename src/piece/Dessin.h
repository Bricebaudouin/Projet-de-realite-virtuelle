// Le dessin de la piece, en deux temps :
//   1. PreparerImage fait la liste des faces a montrer, dans l'ordre, avec leur couleur ;
//   2. DessinerOeil projette cette liste pour un oeil, dans sa moitie de fenetre.
// La premiere etape ne depend presque pas de l'oeil : on peut la faire une fois pour les deux.
#pragma once

#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKXR/NKXR.h"

#include "Lumiere.h"
#include "Objet.h"
#include "Piece.h"

namespace poste {

	// La zone de la fenetre reservee a un oeil, en pixels.
	struct Zone {
		float32 x, y, largeur, hauteur;
	};

	// Un polygone convexe de la piece, pret a etre projete.
	struct Face {
		math::NkVec3f points[Tache::kMax];
		int32 nombre = 0;
		math::NkVec4f couleur;
		// Pour une face de boite : elle ne se voit que de son cote exterieur.
		bool unCote = false;
		math::NkVec3f normale;
	};

	// Une regle d'un metre, graduee tous les 10 cm, que l'on pose contre la chose a mesurer.
	struct Regle {
		const char *lieu;
		math::NkVec3f debut;     // le zero de la regle
		math::NkVec3f direction; // longueur 1 : la regle fait exactement un metre
		math::NkVec3f travers;   // sa largeur, vers le cote libre
	};

	// Les endroits ou la regle peut etre posee (touche R pour passer au suivant).
	NkVector<Regle> PlacerRegles(const Cotes &cotes);

	// Tout ce qu'il faut pour preparer une image. 'murales' : ce qui est colle au mur (le panneau).
	struct Contenu {
		const Cotes &cotes;
		const NkVector<Surface> &surfaces;
		const NkVector<Objet> &objets;
		const Lumiere &lumiere;
		const NkVector<Face> &murales;
		const Regle &regle;
		usize objetVise = Objet::kSol; // il est dessine un peu plus clair
	};

	void PreparerImage(const Contenu &contenu, const math::NkVec3f &oeil, NkVector<Face> &faces);

	void DessinerOeil(renderer::NkRender2D *r2d, const xr::NkXrView &oeil, const Zone &zone, const NkVector<Face> &faces);

	// Une partie au moins de la face est-elle dans le champ de cet oeil ?
	bool EstVisible(const xr::NkXrView &oeil, const Face &face);

	// Un petit carre toujours tourne vers l'oeil, a l'endroit vise.
	void DessinerRepere(renderer::NkRender2D *r2d, const xr::NkXrView &oeil, const Zone &zone,
						const math::NkVec3f &point, const math::NkVec4f &couleur);

	Face FaireQuadrilatere(const math::NkVec3f &a, const math::NkVec3f &b, const math::NkVec3f &c,
						   const math::NkVec3f &d, const math::NkVec4f &couleur);

} // namespace poste
