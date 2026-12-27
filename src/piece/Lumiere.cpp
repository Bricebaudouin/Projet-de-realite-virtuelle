#include "Lumiere.h"

#include "NKMath/NkFunctions.h"

namespace poste {

	using math::NkVec3f;
	using math::NkVec4f;

	void Lumiere::Calculer() {
		// Formule classique de la position du soleil. L'angle horaire vaut 15 degres par heure.
		constexpr float32 k = 0.01745329f;
		const float32 h = (heure - 12.f) * 15.f * k, lat = latitude * k, dec = declinaison * k;
		const float32 est = -math::NkCos(dec) * math::NkSin(h);
		const float32 nord = math::NkSin(dec) * math::NkCos(lat) - math::NkCos(dec) * math::NkCos(h) * math::NkSin(lat);
		const float32 haut = math::NkSin(dec) * math::NkSin(lat) + math::NkCos(dec) * math::NkCos(h) * math::NkCos(lat);
		// La fenetre regarde a peu pres l'est (+Z) ; face a elle, le nord est a gauche (+X).
		versSoleil = { nord, haut, est };
		// Le jour se leve et tombe sur une bande de hauteur de soleil, pas d'un coup.
		const float32 j = (haut + 0.05f) / 0.30f;
		jour = j < 0.f ? 0.f : (j > 1.f ? 1.f : j);
	}

	bool LireLumiere(const char *chemin, Lumiere &lumiere, NkString &erreur) {
		NkVector<LigneTexte> lignes;
		if (!LireFichier(chemin, lignes, erreur)) return false;
		for (usize i = 0; i < lignes.Size(); ++i) {
			const NkString &cle = lignes[i].mots[0];
			float32 *cible = nullptr;
			if (cle == "heure") cible = &lumiere.heure;
			else if (cle == "latitude") cible = &lumiere.latitude;
			else if (cle == "declinaison") cible = &lumiere.declinaison;
			if (cible == nullptr || !lignes[i].Nombre(1, *cible)) {
				erreur = lignes[i].Refus(chemin);
				return false;
			}
		}
		lumiere.Calculer();
		return true;
	}

	NkVec4f Eclairer(const NkVec4f &couleur, const NkVec3f &point, const NkVec3f &normale, const Cotes &cotes,
					 const Lumiere &lumiere) {
		// La lampe du plafond : ce qui regarde vers le haut est un peu plus clair.
		const float32 lampe = 0.74f + 0.12f * normale.y;
		// La fenetre : plus une face est tournee vers elle et proche d'elle, plus elle est claire.
		const NkVec3f fenetre((cotes.FenetreGauche() + cotes.FenetreDroite()) * 0.5f,
							  cotes.fenetreBas + cotes.fenetreHauteur * 0.5f, cotes.profondeur * 0.5f);
		const NkVec3f vers = fenetre - point;
		const float32 distance = vers.Len();
		float32 clarte = lampe;
		if (distance > 0.01f) {
			const float32 face = normale.Dot(vers) / distance;
			if (face > 0.f) clarte += 0.60f * lumiere.jour * face / (1.f + 0.25f * distance * distance);
		}
		auto borne = [](float32 v) { return v > 1.f ? 1.f : v; };
		return { borne(couleur.x * clarte), borne(couleur.y * clarte), borne(couleur.z * clarte), couleur.w };
	}

	namespace {

		// Garde la partie d'une tache ou 'signe * axe <= limite'.
		void Couper(Tache &t, int32 axe, float32 signe, float32 limite) {
			auto reste = [&](const NkVec3f &p) { return limite - signe * (axe == 0 ? p.x : (axe == 1 ? p.y : p.z)); };
			Tache r;
			for (int32 i = 0; i < t.nombre; ++i) {
				const NkVec3f &a = t.points[i], &b = t.points[(i + 1) % t.nombre];
				const float32 da = reste(a), db = reste(b);
				if (da >= 0.f && r.nombre < Tache::kMax) r.points[r.nombre++] = a;
				if ((da >= 0.f) != (db >= 0.f) && r.nombre < Tache::kMax)
					r.points[r.nombre++] = a + (b - a) * (da / (da - db));
			}
			t = r;
		}

	} // namespace

	void ProjeterSoleil(const Cotes &c, const Lumiere &lumiere, NkVector<Tache> &taches) {
		taches.Clear();
		if (!lumiere.EntreParFenetre()) return;
		const float32 x = c.largeur * 0.5f, z = c.profondeur * 0.5f;
		const float32 x0 = c.FenetreGauche(), x1 = c.FenetreDroite();
		const float32 y0 = c.fenetreBas, y1 = y0 + c.fenetreHauteur;
		const NkVec3f coins[4] = { { x0, y0, z }, { x1, y0, z }, { x1, y1, z }, { x0, y1, z } };
		const NkVec3f rayon = lumiere.versSoleil * -1.f; // la lumiere descend du soleil vers la piece

		// Le sol (y = 0), le mur de l'ecran (z = -z), puis les murs de gauche et de droite.
		struct Plan {
			int32 axe;
			float32 valeur;
		};
		const Plan plans[4] = { { 1, 0.f }, { 2, -z }, { 0, -x }, { 0, x } };
		auto lire = [](const NkVec3f &v, int32 axe) { return axe == 0 ? v.x : (axe == 1 ? v.y : v.z); };
		for (const Plan &plan : plans) {
			const float32 pente = lire(rayon, plan.axe);
			if (math::NkAbs(pente) < 0.001f) continue; // le soleil est parallele a ce mur
			Tache t;
			t.nombre = 4;
			bool devant = true;
			for (int32 i = 0; i < 4; ++i) {
				const float32 pas = (plan.valeur - lire(coins[i], plan.axe)) / pente;
				if (pas < 0.f) devant = false; // ce mur est du cote du soleil
				t.points[i] = coins[i] + rayon * pas;
			}
			if (!devant) continue;
			if (plan.axe != 0) { Couper(t, 0, 1.f, x); Couper(t, 0, -1.f, x); }
			if (plan.axe != 1) { Couper(t, 1, 1.f, c.hauteur); Couper(t, 1, -1.f, 0.f); }
			if (plan.axe != 2) { Couper(t, 2, 1.f, z); Couper(t, 2, -1.f, z); }
			if (t.nombre >= 3) taches.PushBack(t);
		}
	}

} // namespace poste
