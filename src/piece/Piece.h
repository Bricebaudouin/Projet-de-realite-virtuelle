// La piece du projet : ses cotes, lues dans un fichier, et ses surfaces.
//
// Repere (le meme que l'espace STAGE du casque) : l'origine est au sol, au centre de la piece.
// X va vers la droite, Y vers le haut, et la personne assise regarde vers -Z (le mur de l'ecran).
// Les cotes sont en centimetres dans le fichier et en metres dans le programme.
#pragma once

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKMath/NkVec.h"

namespace poste {

	using namespace nkentseu;

	struct Cotes {
		float32 largeur = 0.f, profondeur = 0.f, hauteur = 0.f;
		float32 porteLargeur = 0.f, porteHauteur = 0.f, porteCoin = 0.f;
		float32 fenetreLargeur = 0.f, fenetreHauteur = 0.f, fenetreBas = 0.f, fenetreCoin = 0.f;
		float32 yeuxHauteur = 0.f;

		// Les bords de la fenetre sur son mur (mur de derriere, z = profondeur / 2).
		float32 FenetreGauche() const { return -largeur / 2.f + fenetreCoin; }
		float32 FenetreDroite() const { return FenetreGauche() + fenetreLargeur; }
	};

	// Un rectangle de la scene : quatre coins dans l'ordre du tour, et une couleur.
	struct Surface {
		const char *nom;
		math::NkVec3f coins[4];
		math::NkVec4f couleur;
		bool exterieur = false; // la vitre de la fenetre : on y voit le ciel
	};

	// Lit les cotes. En cas de refus, 'erreur' dit quelle ligne ou quelle cote pose probleme.
	bool LireCotes(const char *chemin, Cotes &cotes, NkString &erreur);

	// Construit le sol, le plafond, les quatre murs, la porte et la fenetre.
	// Les murs viennent avant la porte et la fenetre : on dessine dans cet ordre.
	NkVector<Surface> ConstruirePiece(const Cotes &cotes);

	// Remesure la scene construite et compare aux cotes du fichier.
	// Ecrit une ligne par cote dans le journal ; vrai si aucun ecart ne depasse 2 cm.
	bool VerifierPiece(const Cotes &cotes, const NkVector<Surface> &surfaces);

} // namespace poste
