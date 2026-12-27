#include "Saisie.h"

#include "NKMath/NkFunctions.h"

namespace poste {

	using math::NkVec3f;

	namespace {

		constexpr float32 kLoin = 1000.f;
		constexpr float32 kBras = 0.60f; // un petit objet est tenu a 60 cm

		// La distance jusqu'a la boite, ou kLoin. Methode des tranches : le rayon est dans la boite
		// quand il est en meme temps entre les deux faces de chacun des trois axes.
		float32 ToucherBoite(const Rayon &r, const BoitePlacee &b) {
			const NkVec3f axes[3] = { b.droite, { 0.f, 1.f, 0.f }, b.avant };
			const float32 demis[3] = { b.demi.x, b.demi.y, b.demi.z };
			float32 entree = 0.f, sortie = kLoin;
			for (int32 i = 0; i < 3; ++i) {
				const float32 depart = axes[i].Dot(r.origine - b.centre), pente = axes[i].Dot(r.direction);
				if (math::NkAbs(pente) < 1e-6f) {
					if (math::NkAbs(depart) > demis[i]) return kLoin;
					continue;
				}
				float32 t0 = (-demis[i] - depart) / pente, t1 = (demis[i] - depart) / pente;
				if (t0 > t1) { const float32 t = t0; t0 = t1; t1 = t; }
				if (t0 > entree) entree = t0;
				if (t1 < sortie) sortie = t1;
			}
			return entree < sortie ? entree : kLoin;
		}

		// La distance jusqu'a un plan perpendiculaire a un axe, ou kLoin s'il est derriere.
		float32 ToucherPlan(float32 depart, float32 pente, float32 valeur) {
			if (math::NkAbs(pente) < 1e-6f) return kLoin;
			const float32 t = (valeur - depart) / pente;
			return t > 0.f ? t : kLoin;
		}

	} // namespace

	Visee Viser(const Rayon &r, const Cotes &c, const NkVector<BoitePlacee> &boites, usize ignore) {
		const float32 x = c.largeur * 0.5f, z = c.profondeur * 0.5f;
		const float32 sol = ToucherPlan(r.origine.y, r.direction.y, 0.f);
		const float32 murs[5] = { sol, ToucherPlan(r.origine.y, r.direction.y, c.hauteur),
								  ToucherPlan(r.origine.x, r.direction.x, r.direction.x > 0.f ? x : -x),
								  ToucherPlan(r.origine.z, r.direction.z, r.direction.z > 0.f ? z : -z), kLoin };
		Visee v;
		v.distance = kLoin;
		for (float32 d : murs)
			if (d < v.distance) v.distance = d;
		v.sol = v.distance == sol && sol < kLoin;
		for (usize i = 0; i < boites.Size(); ++i) {
			if (boites[i].objet == ignore) continue;
			const float32 d = ToucherBoite(r, boites[i]);
			if (d < v.distance) {
				v.distance = d;
				v.objet = boites[i].objet;
				v.sol = false;
			}
		}
		v.point = r.origine + r.direction * v.distance;
		return v;
	}

	bool BienPlace(const NkVector<Objet> &objets, usize objet, const Cotes &c) {
		NkVector<BoitePlacee> boites;
		PlacerBoites(objets, boites);
		auto bouge = [&](usize o) { return o == objet || objets[o].support == objet; };
		const float32 x = c.largeur * 0.5f + 0.005f, z = c.profondeur * 0.5f + 0.005f;
		for (usize i = 0; i < boites.Size(); ++i) {
			if (!bouge(boites[i].objet)) continue;
			NkVec3f coins[8];
			boites[i].Coins(coins);
			for (const NkVec3f &p : coins)
				if (math::NkAbs(p.x) > x || math::NkAbs(p.z) > z || p.y > c.hauteur) return false;
			for (usize j = 0; j < boites.Size(); ++j)
				if (!bouge(boites[j].objet) && SeTouchent(boites[i], boites[j])) return false;
		}
		return true;
	}

	void Saisie::Prendre(NkVector<Objet> &objets, usize objet) {
		// L'objet quitte son support : sa place est maintenant donnee dans la piece.
		NkVec3f position;
		float32 rotation = 0.f;
		PlaceObjet(objets, objet, position, rotation);
		objets[objet].position = position;
		objets[objet].rotation = rotation;
		objets[objet].support = Objet::kSol;
		mObjet = objet;
	}

	void Saisie::Suivre(NkVector<Objet> &objets, const Rayon &rayon, const Cotes &c) const {
		if (!Tient()) return;
		Objet &o = objets[mObjet];
		if (o.meuble) {
			const Visee v = Viser(rayon, c, NkVector<BoitePlacee>(), Objet::kSol);
			if (v.sol) o.position = { v.point.x, 0.f, v.point.z };
		} else {
			o.position = rayon.origine + rayon.direction * kBras;
			if (o.position.y < 0.f) o.position.y = 0.f;
		}
	}

	void Saisie::Tourner15(NkVector<Objet> &objets) const {
		if (Tient()) objets[mObjet].rotation += 15.f * 0.01745329f;
	}

	bool Saisie::Poser(NkVector<Objet> &objets, const Cotes &cotes) {
		if (!Tient()) return true;
		const Objet enMain = objets[mObjet];
		Objet &o = objets[mObjet];
		if (!o.meuble) {
			for (usize i = 0; i < objets.Size(); ++i) {
				const Objet &s = objets[i];
				const float32 dessus = s.hauteurDessus + s.montee;
				if (i == mObjet || s.hauteurDessus <= 0.f || enMain.position.y < dessus - 0.05f) continue;
				// Le milieu de l'objet, vu du meuble, est-il au-dessus de sa boite la plus haute ?
				const NkVec3f local = Tourner(enMain.position - s.position, -s.rotation);
				const Boite &plateau = s.boites[0];
				if (math::NkAbs(local.x - plateau.centre.x) > plateau.demi.x ||
					math::NkAbs(local.z - plateau.centre.z) > plateau.demi.z)
					continue;
				o.support = i;
				o.position = local;
				o.rotation = enMain.rotation - s.rotation;
			}
		}
		o.position.y = 0.f;
		if (!BienPlace(objets, mObjet, cotes)) {
			o = enMain;
			return false;
		}
		mObjet = Objet::kSol;
		return true;
	}

} // namespace poste
