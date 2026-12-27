#include "Tri.h"

namespace poste {

	using math::NkVec3f;

	namespace {

		// 'a' peut-elle cacher 'b' a cet oeil ?
		// Non, s'il existe une face plane entre les deux boites avec l'oeil et 'b' du meme cote.
		bool PeutCacher(const BoitePlacee &a, const NkVec3f (&coinsA)[8], const BoitePlacee &b,
						const NkVec3f (&coinsB)[8], const NkVec3f &oeil) {
			constexpr float32 e = 0.0005f; // deux boites posees l'une sur l'autre se touchent
			for (int32 f = 0; f < 6; ++f) {
				// Une face de 'a' : 'b' et l'oeil sont tous les deux devant elle.
				if (a.DevantFace(f, oeil) >= 0.f) {
					bool devant = true;
					for (int32 i = 0; i < 8 && devant; ++i) devant = a.DevantFace(f, coinsB[i]) >= -e;
					if (devant) return false;
				}
				// Une face de 'b' : 'a' est devant elle, l'oeil est derriere avec 'b'.
				if (b.DevantFace(f, oeil) <= 0.f) {
					bool devant = true;
					for (int32 i = 0; i < 8 && devant; ++i) devant = b.DevantFace(f, coinsA[i]) >= -e;
					if (devant) return false;
				}
			}
			return true;
		}

		struct Coins {
			NkVec3f p[8];
		};

	} // namespace

	void TrierBoites(const NkVector<BoitePlacee> &boites, const NkVec3f &oeil, NkVector<usize> &ordre) {
		const usize n = boites.Size();
		ordre.Clear();
		NkVector<Coins> coins;
		for (usize i = 0; i < n; ++i) {
			Coins c;
			boites[i].Coins(c.p);
			coins.PushBack(c);
		}
		// attente[i] : combien de boites pas encore dessinees 'i' peut cacher.
		// Une boite est prete quand tout ce qu'elle peut cacher est deja dessine.
		NkVector<uint8> cache;
		NkVector<int32> attente;
		for (usize i = 0; i < n; ++i) {
			attente.PushBack(0);
			for (usize j = 0; j < n; ++j) {
				const bool oui = i != j && PeutCacher(boites[i], coins[i].p, boites[j], coins[j].p, oeil);
				cache.PushBack(oui ? 1 : 0);
				if (oui) ++attente[i];
			}
		}
		constexpr int32 kDessinee = -1;
		for (usize fait = 0; fait < n; ++fait) {
			// S'il y a un cercle (A cache B, B cache C, C cache A), aucune n'est prete :
			// on prend alors la plus lointaine parmi celles qui attendent le moins.
			usize choix = n;
			for (usize i = 0; i < n; ++i) {
				if (attente[i] == kDessinee) continue;
				if (choix == n || attente[i] < attente[choix] ||
					(attente[i] == attente[choix] &&
					 boites[i].centre.Distance(oeil) > boites[choix].centre.Distance(oeil)))
					choix = i;
			}
			ordre.PushBack(choix);
			attente[choix] = kDessinee;
			for (usize i = 0; i < n; ++i)
				if (attente[i] != kDessinee && cache[i * n + choix]) --attente[i];
		}
	}

} // namespace poste
