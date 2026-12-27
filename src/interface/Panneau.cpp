#include "Panneau.h"

namespace poste {

	using math::NkVec3f;
	using math::NkVec4f;

	namespace {

		// Chaque lettre fait 5 colonnes de 7 points. Un nombre = une colonne, le bit 0 est en haut.
		struct Lettre {
			char c;
			uint8 colonnes[5];
		};
		const Lettre kLettres[] = {
			{ '%', { 0x23, 0x13, 0x08, 0x64, 0x62 } }, { '\'', { 0x00, 0x05, 0x03, 0x00, 0x00 } },
			{ '+', { 0x08, 0x08, 0x3E, 0x08, 0x08 } }, { ',', { 0x00, 0x50, 0x30, 0x00, 0x00 } },
			{ '-', { 0x08, 0x08, 0x08, 0x08, 0x08 } }, { '.', { 0x00, 0x60, 0x60, 0x00, 0x00 } },
			{ '/', { 0x20, 0x10, 0x08, 0x04, 0x02 } }, { ':', { 0x00, 0x36, 0x36, 0x00, 0x00 } },
			{ '0', { 0x3E, 0x51, 0x49, 0x45, 0x3E } }, { '1', { 0x00, 0x42, 0x7F, 0x40, 0x00 } },
			{ '2', { 0x42, 0x61, 0x51, 0x49, 0x46 } }, { '3', { 0x21, 0x41, 0x45, 0x4B, 0x31 } },
			{ '4', { 0x18, 0x14, 0x12, 0x7F, 0x10 } }, { '5', { 0x27, 0x45, 0x45, 0x45, 0x39 } },
			{ '6', { 0x3C, 0x4A, 0x49, 0x49, 0x30 } }, { '7', { 0x01, 0x71, 0x09, 0x05, 0x03 } },
			{ '8', { 0x36, 0x49, 0x49, 0x49, 0x36 } }, { '9', { 0x06, 0x49, 0x49, 0x29, 0x1E } },
			{ 'A', { 0x7E, 0x11, 0x11, 0x11, 0x7E } }, { 'B', { 0x7F, 0x49, 0x49, 0x49, 0x36 } },
			{ 'C', { 0x3E, 0x41, 0x41, 0x41, 0x22 } }, { 'D', { 0x7F, 0x41, 0x41, 0x22, 0x1C } },
			{ 'E', { 0x7F, 0x49, 0x49, 0x49, 0x41 } }, { 'F', { 0x7F, 0x09, 0x09, 0x09, 0x01 } },
			{ 'G', { 0x3E, 0x41, 0x49, 0x49, 0x7A } }, { 'H', { 0x7F, 0x08, 0x08, 0x08, 0x7F } },
			{ 'I', { 0x00, 0x41, 0x7F, 0x41, 0x00 } }, { 'J', { 0x20, 0x40, 0x41, 0x3F, 0x01 } },
			{ 'K', { 0x7F, 0x08, 0x14, 0x22, 0x41 } }, { 'L', { 0x7F, 0x40, 0x40, 0x40, 0x40 } },
			{ 'M', { 0x7F, 0x02, 0x0C, 0x02, 0x7F } }, { 'N', { 0x7F, 0x04, 0x08, 0x10, 0x7F } },
			{ 'O', { 0x3E, 0x41, 0x41, 0x41, 0x3E } }, { 'P', { 0x7F, 0x09, 0x09, 0x09, 0x06 } },
			{ 'Q', { 0x3E, 0x41, 0x51, 0x21, 0x5E } }, { 'R', { 0x7F, 0x09, 0x19, 0x29, 0x46 } },
			{ 'S', { 0x46, 0x49, 0x49, 0x49, 0x31 } }, { 'T', { 0x01, 0x01, 0x7F, 0x01, 0x01 } },
			{ 'U', { 0x3F, 0x40, 0x40, 0x40, 0x3F } }, { 'V', { 0x1F, 0x20, 0x40, 0x20, 0x1F } },
			{ 'W', { 0x3F, 0x40, 0x38, 0x40, 0x3F } }, { 'X', { 0x63, 0x14, 0x08, 0x14, 0x63 } },
			{ 'Y', { 0x07, 0x08, 0x70, 0x08, 0x07 } }, { 'Z', { 0x61, 0x51, 0x49, 0x45, 0x43 } },
		};

		const uint8 *Trouver(char c) {
			for (const Lettre &l : kLettres)
				if (l.c == c) return l.colonnes;
			return nullptr; // l'espace, ou un caractere que le panneau ne connait pas
		}

		// Appelle 'trait(bande, debut, longueur)' pour chaque suite de points allumes.
		// debout : les bandes sont les 5 colonnes ; sinon, les 7 lignes.
		template <typename Fonction> void ParcourirTraits(const uint8 *colonnes, bool debout, Fonction trait) {
			const int32 bandes = debout ? 5 : 7, points = debout ? 7 : 5;
			auto allume = [&](int32 bande, int32 point) {
				return ((debout ? colonnes[bande] >> point : colonnes[point] >> bande) & 1) != 0;
			};
			for (int32 b = 0; b < bandes; ++b) {
				for (int32 i = 0; i < points; ++i) {
					if (!allume(b, i)) continue;
					const int32 debut = i;
					while (i < points && allume(b, i)) ++i;
					trait(b, debut, i - debut);
				}
			}
		}

		int32 CompterTraits(const uint8 *colonnes, bool debout) {
			int32 n = 0;
			ParcourirTraits(colonnes, debout, [&](int32, int32, int32) { ++n; });
			return n;
		}

		bool Pareilles(const NkVector<Panneau::Ligne> &a, const NkVector<Panneau::Ligne> &b) {
			if (a.Size() != b.Size()) return false;
			for (usize i = 0; i < a.Size(); ++i) {
				const NkVec4f &x = a[i].couleur, &y = b[i].couleur;
				if (!(a[i].texte == b[i].texte) || x.x != y.x || x.y != y.y || x.z != y.z) return false;
			}
			return true;
		}

	} // namespace

	void Panneau::Ecrire(const NkVector<Ligne> &lignes) {
		if (Pareilles(lignes, mLignes)) return;
		mLignes = lignes;
		constexpr float32 p = kPoint;
		constexpr float32 kPas = 6.f * p, kInterligne = 11.f * p, kMarge = 6.f * p;
		const float32 l = (float32)kColonnes * kPas + 2.f * kMarge;
		const float32 h = (float32)lignes.Size() * kInterligne + 2.f * kMarge;
		const float32 x0 = mCentre.x - l * 0.5f, y0 = mCentre.y + h * 0.5f, z = mCentre.z;

		mFaces.Clear();
		auto rectangle = [&](float32 x, float32 y, float32 largeur, float32 hauteur, const NkVec4f &couleur) {
			mFaces.PushBack(FaireQuadrilatere({ x, y - hauteur, z }, { x + largeur, y - hauteur, z },
											  { x + largeur, y, z }, { x, y, z }, couleur));
		};
		rectangle(x0, y0, l, h, { 0.07f, 0.09f, 0.13f, 1.f });

		for (usize i = 0; i < lignes.Size(); ++i) {
			const NkString &texte = lignes[i].texte;
			const float32 y = y0 - kMarge - (float32)i * kInterligne;
			for (usize k = 0; k < texte.Size() && k < (usize)kColonnes; ++k) {
				const uint8 *colonnes = Trouver(texte[k]);
				if (colonnes == nullptr) continue;
				const float32 x = x0 + kMarge + (float32)k * kPas;
				// Les points voisins font un seul rectangle, dans le sens qui en demande le moins.
				const bool debout = CompterTraits(colonnes, true) <= CompterTraits(colonnes, false);
				ParcourirTraits(colonnes, debout, [&](int32 bande, int32 debut, int32 longueur) {
					const float32 lp = p * (float32)longueur;
					if (debout) rectangle(x + p * (float32)bande, y - p * (float32)debut, p, lp, lignes[i].couleur);
					else rectangle(x + p * (float32)debut, y - p * (float32)bande, lp, p, lignes[i].couleur);
				});
			}
		}
	}

	NkVector<Panneau::Ligne> Rediger(const Confort &c, const Recommandations &r, const EtatPoste &e) {
		const NkVec4f blanc = { 0.92f, 0.94f, 0.96f, 1.f }, gris = { 0.60f, 0.66f, 0.74f, 1.f };
		const NkVec4f vert = { 0.45f, 0.90f, 0.50f, 1.f }, orange = { 1.f, 0.66f, 0.25f, 1.f };
		auto cm = [](float32 metres) { return metres * 100.f; };

		NkVector<Panneau::Ligne> l;
		l.PushBack({ "LE POSTE DE TRAVAIL", blanc });

		const char *avis = c.distanceOk ? "BON" : (c.distance < r.distanceMin ? "TROP PRES" : "TROP LOIN");
		l.PushBack({ NkString::Format("OEIL-ECRAN : %.0f CM - %s", cm(c.distance), avis), c.distanceOk ? vert : orange });

		avis = c.hauteurOk ? "BON" : (c.ecranSousYeux > 0.f ? "TROP BAS" : "TROP HAUT");
		l.PushBack({ NkString::Format("HAUT ECRAN - YEUX : %+.0f CM - %s", -cm(c.ecranSousYeux), avis),
					 c.hauteurOk ? vert : orange });
		l.PushBack({ NkString::Format("REGARD : %.0f DEGRES %s", c.angleRegard < 0.f ? -c.angleRegard : c.angleRegard,
									  c.angleRegard < 0.f ? "VERS LE HAUT" : "VERS LE BAS"),
					 blanc });

		if (c.fenetre == Fenetre::DansLeDos) l.PushBack({ "FENETRE DANS LE DOS : REFLETS", orange });
		else if (c.fenetre == Fenetre::EnFace) l.PushBack({ "FENETRE EN FACE : EBLOUISSEMENT", orange });
		else if (!c.fenetreOk) l.PushBack({ NkString::Format("FENETRE TROP PRES : %.0f CM", cm(c.ecranFenetre)), orange });
		else l.PushBack({ "FENETRE DE COTE - BON", vert });

		l.PushBack({ NkString::Format("CHAISE %.0f   BUREAU %.0f   ECRAN %.0f", cm(e.chaise), cm(e.bureau), cm(e.ecran)), blanc });
		const int32 minutes = (int32)(e.heure * 60.f + 0.5f);
		l.PushBack({ NkString::Format("HEURE %02d:%02d   %s", minutes / 60, minutes % 60,
									  e.soleil ? "SOLEIL DANS LA PIECE" : ""), blanc });
		l.PushBack({ NkString::Format("ECART DES YEUX %.0f MM", e.ecart * 1000.f), gris });
		l.PushBack({ e.message, blanc });
		return l;
	}

} // namespace poste
