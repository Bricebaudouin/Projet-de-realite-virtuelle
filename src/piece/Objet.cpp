#include "Objet.h"

#include "NKMath/NkFunctions.h"

namespace poste {

	using math::NkVec3f;
	using math::NkVec4f;

	namespace {

		constexpr float32 kDegres = 0.01745329f; // un degre en radians

		// « boite x bas z largeur hauteur profondeur rouge vert bleu », en cm et couleurs de 0 a 1.
		bool LireBoite(const LigneTexte &ligne, bool pied, Boite &boite) {
			float32 v[9];
			for (usize i = 0; i < 9; ++i)
				if (!ligne.Nombre(i + 1, v[i])) return false;
			if (v[3] <= 0.f || v[4] < 0.f || v[5] <= 0.f) return false;
			boite.demi = NkVec3f(v[3], v[4], v[5]) * 0.005f;
			boite.centre = NkVec3f(v[0], v[1] + v[4] * 0.5f, v[2]) * 0.01f;
			boite.couleur = { v[6], v[7], v[8], 1.f };
			boite.pied = pied;
			return true;
		}

		bool LireObjet(const char *chemin, Objet &o, NkString &erreur) {
			NkVector<LigneTexte> lignes;
			if (!LireFichier(chemin, lignes, erreur)) return false;
			for (usize i = 0; i < lignes.Size(); ++i) {
				const LigneTexte &l = lignes[i];
				const NkString &cle = l.mots[0];
				bool ok = true;
				float32 a = 0.f, b = 0.f;
				if (cle == "nom" && l.mots.Size() > 1) o.nom = l.mots[1];
				else if (cle == "sur" && l.mots.Size() > 1) o.nomSupport = l.mots[1];
				else if (cle == "meuble") o.meuble = true;
				else if (cle == "place") {
					ok = l.Nombre(1, a) && l.Nombre(2, b);
					o.position = NkVec3f(a, 0.f, b) * 0.01f;
				} else if (cle == "rotation") {
					ok = l.Nombre(1, a);
					o.rotation = a * kDegres;
				} else if (cle == "dessus") {
					ok = l.Nombre(1, a) && a > 0.f;
					o.hauteurDessus = a * 0.01f;
				} else if (cle == "boite" || cle == "pied") {
					Boite boite;
					ok = LireBoite(l, cle == "pied", boite);
					o.boites.PushBack(boite);
				} else ok = false;
				if (!ok) {
					erreur = l.Refus(chemin);
					return false;
				}
			}
			if (o.nom.Size() == 0 || o.boites.Size() == 0) {
				erreur = NkString::Format("%s : il manque le nom ou les boites", chemin);
				return false;
			}
			return true;
		}

	} // namespace

	NkVec3f Tourner(const NkVec3f &v, float32 angle) {
		const float32 c = math::NkCos(angle), s = math::NkSin(angle);
		return { c * v.x + s * v.z, v.y, -s * v.x + c * v.z };
	}

	NkVec3f BoitePlacee::Normale(int32 f) const {
		const NkVec3f axe = f < 2 ? droite : (f < 4 ? NkVec3f(0.f, 1.f, 0.f) : avant);
		return f % 2 == 0 ? axe : axe * -1.f;
	}

	float32 BoitePlacee::DevantFace(int32 f, const NkVec3f &point) const {
		return Normale(f).Dot(point - centre) - DemiSelon(f);
	}

	void BoitePlacee::Coins(NkVec3f (&coins)[8]) const {
		for (int32 i = 0; i < 8; ++i)
			coins[i] = centre + droite * (i & 1 ? demi.x : -demi.x) + NkVec3f(0.f, i & 2 ? demi.y : -demi.y, 0.f) +
					   avant * (i & 4 ? demi.z : -demi.z);
	}

	usize ChercherObjet(const NkVector<Objet> &objets, const char *nom) {
		for (usize i = 0; i < objets.Size(); ++i)
			if (objets[i].nom == nom) return i;
		return Objet::kSol;
	}

	bool LireObjets(const char *liste, NkVector<Objet> &objets, NkString &erreur) {
		NkVector<LigneTexte> lignes;
		if (!LireFichier(liste, lignes, erreur)) return false;
		for (usize i = 0; i < lignes.Size(); ++i) {
			Objet o;
			if (!LireObjet(lignes[i].mots[0].CStr(), o, erreur)) return false;
			objets.PushBack(o);
		}
		// Un support est pose au sol : une seule hauteur d'empilement suffit a un bureau.
		for (usize i = 0; i < objets.Size(); ++i) {
			Objet &o = objets[i];
			if (o.nomSupport.Size() == 0) continue;
			o.support = ChercherObjet(objets, o.nomSupport.CStr());
			if (o.support == Objet::kSol || objets[o.support].hauteurDessus <= 0.f ||
				objets[o.support].nomSupport.Size() > 0) {
				erreur = NkString::Format("%s : rien ne peut etre pose sur « %s »", o.nom.CStr(), o.nomSupport.CStr());
				return false;
			}
		}
		return true;
	}

	void PlaceObjet(const NkVector<Objet> &objets, usize i, NkVec3f &position, float32 &rotation) {
		const Objet &o = objets[i];
		position = o.position;
		rotation = o.rotation;
		if (o.support == Objet::kSol) return;
		const Objet &s = objets[o.support];
		position = s.position + Tourner(o.position, s.rotation);
		position.y += s.hauteurDessus + s.montee;
		rotation += s.rotation;
	}

	void PlacerBoites(const NkVector<Objet> &objets, NkVector<BoitePlacee> &boites) {
		boites.Clear();
		for (usize i = 0; i < objets.Size(); ++i) {
			NkVec3f position;
			float32 rotation = 0.f;
			PlaceObjet(objets, i, position, rotation);
			const float32 montee = objets[i].montee;
			for (usize k = 0; k < objets[i].boites.Size(); ++k) {
				Boite b = objets[i].boites[k];
				b.centre.y += b.pied ? montee * 0.5f : montee;
				if (b.pied) b.demi.y += montee * 0.5f;
				if (b.demi.y <= 0.f) continue; // une cale de hauteur nulle ne se voit pas
				boites.PushBack({ position + Tourner(b.centre, rotation), b.demi, Tourner({ 1.f, 0.f, 0.f }, rotation),
								  Tourner({ 0.f, 0.f, 1.f }, rotation), b.couleur, i });
			}
		}
	}

	bool SeTouchent(const BoitePlacee &a, const BoitePlacee &b) {
		// Theoreme des axes separateurs. Les boites restent droites : la verticale et les
		// quatre axes horizontaux suffisent.
		constexpr float32 kTolerance = 0.005f;
		const NkVec3f axes[5] = { { 0.f, 1.f, 0.f }, a.droite, a.avant, b.droite, b.avant };
		const NkVec3f ecart = b.centre - a.centre;
		for (const NkVec3f &axe : axes) {
			auto rayon = [&](const BoitePlacee &p) {
				return math::NkAbs(axe.Dot(p.droite)) * p.demi.x + math::NkAbs(axe.y) * p.demi.y +
					   math::NkAbs(axe.Dot(p.avant)) * p.demi.z;
			};
			if (math::NkAbs(axe.Dot(ecart)) > rayon(a) + rayon(b) - kTolerance) return false;
		}
		return true;
	}

} // namespace poste
