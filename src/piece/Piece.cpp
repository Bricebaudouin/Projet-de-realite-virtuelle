#include "Piece.h"

#include "Lecture.h"

#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"

#include <cstring>

namespace poste {

	using math::NkVec3f;
	using math::NkVec4f;

	namespace {

		// Le lien entre le nom ecrit dans le fichier et le champ de Cotes.
		struct Champ {
			const char *nom;
			float32 Cotes::*valeur;
		};

		const Champ kChamps[] = {
			{ "piece_largeur", &Cotes::largeur },
			{ "piece_profondeur", &Cotes::profondeur },
			{ "piece_hauteur", &Cotes::hauteur },
			{ "porte_largeur", &Cotes::porteLargeur },
			{ "porte_hauteur", &Cotes::porteHauteur },
			{ "porte_coin", &Cotes::porteCoin },
			{ "fenetre_largeur", &Cotes::fenetreLargeur },
			{ "fenetre_hauteur", &Cotes::fenetreHauteur },
			{ "fenetre_bas", &Cotes::fenetreBas },
			{ "fenetre_coin", &Cotes::fenetreCoin },
			{ "yeux_hauteur", &Cotes::yeuxHauteur },
		};

	} // namespace

	bool LireCotes(const char *chemin, Cotes &cotes, NkString &erreur) {
		NkVector<LigneTexte> lignes;
		if (!LireFichier(chemin, lignes, erreur)) return false;
		for (usize i = 0; i < lignes.Size(); ++i) {
			float32 cm = 0.f;
			bool connue = false;
			for (const Champ &champ : kChamps) {
				if (!(lignes[i].mots[0] == champ.nom)) continue;
				connue = lignes[i].Nombre(1, cm) && cm > 0.f;
				cotes.*champ.valeur = cm / 100.f;
			}
			if (!connue) {
				erreur = lignes[i].Refus(chemin);
				return false;
			}
		}
		for (const Champ &champ : kChamps) {
			if (cotes.*champ.valeur <= 0.f) {
				erreur = NkString::Format("%s : la cote %s manque", chemin, champ.nom);
				return false;
			}
		}
		// Une porte ou une fenetre qui depasse de son mur est une faute de mesure.
		if (cotes.porteCoin + cotes.porteLargeur > cotes.largeur || cotes.porteHauteur > cotes.hauteur) {
			erreur = "la porte depasse du mur";
			return false;
		}
		if (cotes.fenetreCoin + cotes.fenetreLargeur > cotes.largeur ||
			cotes.fenetreBas + cotes.fenetreHauteur > cotes.hauteur) {
			erreur = "la fenetre depasse du mur";
			return false;
		}
		return true;
	}

	NkVector<Surface> ConstruirePiece(const Cotes &c) {
		const float32 g = -c.largeur / 2.f, d = c.largeur / 2.f;       // gauche, droite
		const float32 av = -c.profondeur / 2.f, ar = c.profondeur / 2.f; // avant (ecran), arriere (fenetre)
		const float32 h = c.hauteur;

		NkVector<Surface> s;
		s.PushBack({ "sol", { { g, 0, av }, { d, 0, av }, { d, 0, ar }, { g, 0, ar } }, { 0.50f, 0.42f, 0.34f, 1.f } });
		s.PushBack({ "plafond", { { g, h, av }, { d, h, av }, { d, h, ar }, { g, h, ar } }, { 0.93f, 0.93f, 0.91f, 1.f } });
		s.PushBack({ "mur ecran", { { g, 0, av }, { d, 0, av }, { d, h, av }, { g, h, av } }, { 0.80f, 0.78f, 0.72f, 1.f } });
		s.PushBack({ "mur fenetre", { { d, 0, ar }, { g, 0, ar }, { g, h, ar }, { d, h, ar } }, { 0.72f, 0.70f, 0.65f, 1.f } });
		s.PushBack({ "mur gauche", { { g, 0, ar }, { g, 0, av }, { g, h, av }, { g, h, ar } }, { 0.76f, 0.74f, 0.68f, 1.f } });
		s.PushBack({ "mur droit", { { d, 0, av }, { d, 0, ar }, { d, h, ar }, { d, h, av } }, { 0.76f, 0.74f, 0.68f, 1.f } });

		// La porte est sur le mur de l'ecran. Son bord gauche est a porteCoin du coin gauche.
		const float32 p0 = g + c.porteCoin, p1 = p0 + c.porteLargeur, hp = c.porteHauteur;
		s.PushBack({ "porte", { { p0, 0, av }, { p1, 0, av }, { p1, hp, av }, { p0, hp, av } }, { 0.58f, 0.60f, 0.64f, 1.f } });

		// La fenetre est sur le mur de derriere, pres du meme coin que la porte.
		const float32 f0 = c.FenetreGauche(), f1 = c.FenetreDroite();
		const float32 b0 = c.fenetreBas, b1 = b0 + c.fenetreHauteur;
		s.PushBack({ "fenetre",
					 { { f1, b0, ar }, { f0, b0, ar }, { f0, b1, ar }, { f1, b1, ar } },
					 { 0.62f, 0.82f, 0.95f, 1.f },
					 true });
		return s;
	}

	bool VerifierPiece(const Cotes &c, const NkVector<Surface> &surfaces) {
		auto trouver = [&](const char *nom) -> const Surface & {
			for (usize i = 0; i < surfaces.Size(); ++i)
				if (std::strcmp(surfaces[i].nom, nom) == 0) return surfaces[i];
			return surfaces[0];
		};
		// Dans chaque surface verticale : coins 0-1 = le bas, coins 1-2 = la hauteur.
		const Surface &avant = trouver("mur ecran"), &gauche = trouver("mur gauche"), &arriere = trouver("mur fenetre");
		const Surface &porte = trouver("porte"), &fenetre = trouver("fenetre");

		struct Controle {
			const char *nom;
			float32 attendu, obtenu;
		};
		const Controle controles[] = {
			{ "piece, largeur", c.largeur, avant.coins[0].Distance(avant.coins[1]) },
			{ "piece, profondeur", c.profondeur, gauche.coins[0].Distance(gauche.coins[1]) },
			{ "piece, hauteur", c.hauteur, avant.coins[1].Distance(avant.coins[2]) },
			{ "porte, largeur", c.porteLargeur, porte.coins[0].Distance(porte.coins[1]) },
			{ "porte, hauteur", c.porteHauteur, porte.coins[1].Distance(porte.coins[2]) },
			{ "porte, distance au coin", c.porteCoin, porte.coins[0].x - avant.coins[0].x },
			{ "fenetre, largeur", c.fenetreLargeur, fenetre.coins[0].Distance(fenetre.coins[1]) },
			{ "fenetre, hauteur", c.fenetreHauteur, fenetre.coins[1].Distance(fenetre.coins[2]) },
			{ "fenetre, bas au sol", c.fenetreBas, fenetre.coins[1].y },
			{ "fenetre, distance au coin", c.fenetreCoin, fenetre.coins[1].x - arriere.coins[1].x },
		};
		bool ok = true;
		for (const Controle &k : controles) {
			const float32 ecart = math::NkAbs(k.obtenu - k.attendu);
			if (ecart > 0.02f) ok = false;
			logger.Infof("[Cotes] %-26s mesure %6.1f cm, scene %6.1f cm, ecart %4.1f cm\n", k.nom, k.attendu * 100.f,
						 k.obtenu * 100.f, ecart * 100.f);
		}
		return ok;
	}

} // namespace poste
