#include "Conseils.h"

#include "NKMath/NkFunctions.h"

namespace poste {

	using math::NkVec3f;

	namespace {
		constexpr float32 kEnDegres = 57.29578f;
	}

	bool LireRecommandations(const char *chemin, Recommandations &r, NkString &erreur) {
		struct Champ {
			const char *nom;
			float32 *valeur;
			float32 echelle; // les longueurs sont en cm dans le fichier
			bool lu;
		};
		Champ champs[] = {
			{ "distance_min", &r.distanceMin, 0.01f, false },
			{ "distance_max", &r.distanceMax, 0.01f, false },
			{ "tolerance_haut_ecran", &r.toleranceHaut, 0.01f, false },
			{ "distance_fenetre_min", &r.distanceFenetre, 0.01f, false },
			{ "tolerance_angle_fenetre", &r.toleranceFenetre, 1.f, false },
		};
		NkVector<LigneTexte> lignes;
		if (!LireFichier(chemin, lignes, erreur)) return false;
		for (usize i = 0; i < lignes.Size(); ++i) {
			bool ok = false;
			for (Champ &c : champs) {
				float32 v = 0.f;
				if (!(lignes[i].mots[0] == c.nom) || !lignes[i].Nombre(1, v)) continue;
				*c.valeur = v * c.echelle;
				c.lu = ok = true;
			}
			if (!ok) {
				erreur = lignes[i].Refus(chemin);
				return false;
			}
		}
		for (const Champ &c : champs) {
			if (c.lu) continue;
			erreur = NkString::Format("%s : %s manque", chemin, c.nom);
			return false;
		}
		return true;
	}

	bool TrouverEcran(const NkVector<Objet> &objets, Ecran &ecran) {
		const usize ordi = ChercherObjet(objets, "ordinateur");
		if (ordi == Objet::kSol) return false;
		NkVector<BoitePlacee> boites;
		PlacerBoites(objets, boites);
		for (usize i = 0; i < boites.Size(); ++i) {
			if (boites[i].objet != ordi) continue;
			// On garde la derniere : la dalle. L'avant-derniere est le cadre, un peu plus haut.
			const float32 haut = boites[i].centre.y + boites[i].demi.y;
			if (haut > ecran.haut) ecran.haut = haut;
			ecran.centre = boites[i].centre;
			ecran.normale = boites[i].avant;
		}
		return true;
	}

	Confort Evaluer(const NkVec3f &yeux, const Ecran &ecran, const Cotes &cotes, const Recommandations &r) {
		Confort c;
		const NkVec3f vers = ecran.centre - yeux;
		c.distance = vers.Len();
		c.angleRegard = math::NkAtan2(-vers.y, math::NkSqrt(vers.x * vers.x + vers.z * vers.z)) * kEnDegres;
		c.ecranSousYeux = yeux.y - ecran.haut;

		// La fenetre est sur le mur z = profondeur / 2 et regarde vers +Z.
		// Un ecran qui regarde aussi vers +Z lui fait face : la personne lui tourne le dos.
		const NkVec3f fenetre((cotes.FenetreGauche() + cotes.FenetreDroite()) * 0.5f, ecran.centre.y,
							  cotes.profondeur * 0.5f);
		c.ecranFenetre = fenetre.Distance(ecran.centre);
		const float32 z = ecran.normale.z > 1.f ? 1.f : (ecran.normale.z < -1.f ? -1.f : ecran.normale.z);
		const float32 angle = math::NkAcos(z) * kEnDegres; // 0 : dans le dos, 180 : en face
		if (angle < 90.f - r.toleranceFenetre) c.fenetre = Fenetre::DansLeDos;
		else if (angle > 90.f + r.toleranceFenetre) c.fenetre = Fenetre::EnFace;

		// Un demi-centimetre de marge : une cote mesuree au centimetre ne doit pas clignoter.
		constexpr float32 e = 0.005f;
		c.distanceOk = c.distance >= r.distanceMin - e && c.distance <= r.distanceMax + e;
		c.hauteurOk = math::NkAbs(c.ecranSousYeux) <= r.toleranceHaut + e;
		c.fenetreOk = c.fenetre == Fenetre::DeCote && c.ecranFenetre >= r.distanceFenetre;
		return c;
	}

} // namespace poste
