// Les objets du bureau. Chacun est decrit dans un fichier : sa place et les boites qui le forment.
//
// Un objet peut etre pose sur un autre (la souris sur le bureau). Sa position est alors donnee
// dans le repere du support : quand le bureau monte ou bouge, la souris suit.
#pragma once

#include "Lecture.h"

#include "NKMath/NkVec.h"

namespace poste {

	// Une boite droite, dans le repere de son objet, en metres.
	struct Boite {
		math::NkVec3f centre; // y est au milieu de la hauteur
		math::NkVec3f demi;   // moities de largeur, hauteur, profondeur
		math::NkVec4f couleur;
		// Un pied va du sol a la partie haute : quand l'objet monte, il s'allonge.
		// Les autres boites, elles, montent sans changer de taille.
		bool pied = false;
	};

	// Une boite placee dans la piece : elle est tournee seulement autour de l'axe vertical.
	struct BoitePlacee {
		math::NkVec3f centre, demi;
		math::NkVec3f droite, avant; // les axes horizontaux de la boite, de longueur 1
		math::NkVec4f couleur;
		usize objet = 0;

		// Le centre et la normale de la face 'f' : +droite, -droite, +haut, -haut, +avant, -avant.
		math::NkVec3f Normale(int32 f) const;
		float32 DemiSelon(int32 f) const { return f < 2 ? demi.x : (f < 4 ? demi.y : demi.z); }
		// A quelle distance le point est-il devant la face ? Negatif : derriere.
		float32 DevantFace(int32 f, const math::NkVec3f &point) const;
		void Coins(math::NkVec3f (&coins)[8]) const;
	};

	struct Objet {
		static constexpr usize kSol = ~(usize)0;

		NkString nom;
		NkString nomSupport; // vide : pose au sol
		usize support = kSol;
		math::NkVec3f position; // y vaut 0 : l'objet repose toujours sur quelque chose
		float32 rotation = 0.f; // autour de l'axe vertical, en radians
		float32 hauteurDessus = 0.f; // metres ; 0 : on ne peut rien poser dessus
		float32 montee = 0.f;        // ce que le reglage a ajoute a la hauteur mesuree
		bool meuble = false;         // un meuble glisse au sol, un petit objet se porte a la main
		NkVector<Boite> boites;
	};

	// Lit tous les objets nommes dans le fichier 'liste' (un chemin par ligne).
	bool LireObjets(const char *liste, NkVector<Objet> &objets, NkString &erreur);

	// La position et la rotation d'un objet dans la piece, support compris.
	void PlaceObjet(const NkVector<Objet> &objets, usize i, math::NkVec3f &position, float32 &rotation);

	// Toutes les boites de tous les objets, placees dans la piece.
	void PlacerBoites(const NkVector<Objet> &objets, NkVector<BoitePlacee> &boites);

	usize ChercherObjet(const NkVector<Objet> &objets, const char *nom);

	// Tourne un vecteur autour de l'axe vertical.
	math::NkVec3f Tourner(const math::NkVec3f &v, float32 angle);

	// Vrai si deux boites se rentrent dedans de plus de 5 mm.
	bool SeTouchent(const BoitePlacee &a, const BoitePlacee &b);

} // namespace poste
