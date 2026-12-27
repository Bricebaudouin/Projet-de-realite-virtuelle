#include "Reglages.h"

#include "NKFileSystem/NkFile.h"
#include "NKMath/NkFunctions.h"

namespace poste {

	using math::NkVec3f;

	namespace {

		// La hauteur mesuree le 26/12/2026 et les limites du reglage, en centimetres.
		// L'ecran est regle au-dessus du bureau : sa montee est la hauteur de la cale.
		struct Limites {
			const char *objet;
			int32 mesure, monteeMin, monteeMax;
		};
		const Limites &Donner(Hauteur h) {
			static const Limites limites[3] = { { "chaise", 35, -5, 25 }, { "bureau", 70, -15, 50 }, { "ordinateur", 20, 0, 40 } };
			return limites[(int32)h];
		}

		int32 EnCm(float32 metres) { return (int32)math::NkFloor(metres * 100.f + 0.5f); }

	} // namespace

	float32 LireHauteur(const NkVector<Objet> &objets, Hauteur h) {
		const Limites &l = Donner(h);
		const usize i = ChercherObjet(objets, l.objet);
		if (i == Objet::kSol) return 0.f;
		NkVec3f position;
		float32 rotation = 0.f;
		PlaceObjet(objets, i, position, rotation);
		return position.y + (float32)l.mesure * 0.01f + objets[i].montee;
	}

	bool Regler(NkVector<Objet> &objets, Hauteur h, int32 cm) {
		const Limites &l = Donner(h);
		const usize i = ChercherObjet(objets, l.objet);
		if (i == Objet::kSol) return false;
		const int32 montee = EnCm(objets[i].montee) + cm;
		if (montee < l.monteeMin || montee > l.monteeMax) return false;
		objets[i].montee = (float32)montee * 0.01f;
		return true;
	}

	bool Enregistrer(const char *chemin, const NkVector<Objet> &objets, float32 heure, float32 ecart) {
		NkString texte = "# Sauvegarde du poste. objet : nom, support, x, z, rotation (radians), montee (metres).\n";
		texte += NkString::Format("heure %.4f\necart %.4f\n", heure, ecart);
		for (usize i = 0; i < objets.Size(); ++i) {
			const Objet &o = objets[i];
			texte += NkString::Format("objet %s %s %.5f %.5f %.5f %.2f\n", o.nom.CStr(),
									  o.support == Objet::kSol ? "sol" : objets[o.support].nom.CStr(), o.position.x,
									  o.position.z, o.rotation, o.montee);
		}
		return NkFile::WriteAllText(chemin, texte.CStr());
	}

	bool Reprendre(const char *chemin, NkVector<Objet> &objets, float32 &heure, float32 &ecart, NkString &erreur) {
		NkVector<LigneTexte> lignes;
		if (!LireFichier(chemin, lignes, erreur)) return false;
		// On travaille sur une copie : une sauvegarde abimee ne doit rien casser.
		NkVector<Objet> copie = objets;
		float32 h = heure, e = ecart;
		for (usize i = 0; i < lignes.Size(); ++i) {
			const LigneTexte &l = lignes[i];
			bool ok = false;
			if (l.mots[0] == "heure") ok = l.Nombre(1, h) && h >= 0.f && h < 24.f;
			else if (l.mots[0] == "ecart") ok = l.Nombre(1, e) && e > 0.f;
			else if (l.mots[0] == "objet" && l.mots.Size() == 7) {
				const usize o = ChercherObjet(copie, l.mots[1].CStr());
				const usize s = l.mots[2] == "sol" ? Objet::kSol : ChercherObjet(copie, l.mots[2].CStr());
				float32 x = 0.f, z = 0.f, r = 0.f, m = 0.f;
				ok = o != Objet::kSol && (s != Objet::kSol || l.mots[2] == "sol") && s != o && l.Nombre(3, x) &&
					 l.Nombre(4, z) && l.Nombre(5, r) && l.Nombre(6, m) &&
					 (s == Objet::kSol || copie[s].hauteurDessus > 0.f);
				if (ok) {
					copie[o].support = s;
					copie[o].position = NkVec3f(x, 0.f, z);
					copie[o].rotation = r;
					copie[o].montee = m;
				}
			}
			if (!ok) {
				erreur = l.Refus(chemin);
				return false;
			}
		}
		objets = copie;
		heure = h;
		ecart = e;
		return true;
	}

} // namespace poste
