#include "Dessin.h"

#include "Tri.h"

#include "NKMath/NkFunctions.h"

namespace poste {

	using math::NkVec2f;
	using math::NkVec3f;
	using math::NkVec4f;

	namespace {

		// Rien n'est dessine a moins de 5 cm de l'oeil.
		constexpr float32 kProche = 0.05f;

		// Un polygone convexe coupe par 5 plans gagne au plus un sommet par plan.
		constexpr int32 kSommetsMax = Tache::kMax + 5;

		// Le champ de vision d'un oeil, en tangentes. Il n'est pas forcement symetrique.
		struct Champ {
			float32 gauche, droite, haut, bas;
		};

		Champ LireChamp(const xr::NkXrFov &fov) {
			return { math::NkTan(fov.angleLeft), math::NkTan(fov.angleRight), math::NkTan(fov.angleUp),
					 math::NkTan(fov.angleDown) };
		}

		// Du repere de la piece au repere de l'oeil : on retire la position, puis la rotation.
		NkVec3f VersOeil(const xr::NkXrView &oeil, const NkVec3f &p) {
			return oeil.orientation.Conjugate() * (p - oeil.position);
		}

		// Du cote visible d'un des 5 plans du champ, le resultat est positif.
		float32 Cote(int32 plan, const Champ &c, const NkVec3f &p) {
			switch (plan) {
				case 0: return -p.z - kProche;
				case 1: return p.x + c.gauche * p.z;
				case 2: return -c.droite * p.z - p.x;
				case 3: return -c.haut * p.z - p.y;
				default: return p.y + c.bas * p.z;
			}
		}

		// Sutherland-Hodgman : garde la partie du polygone que l'oeil peut voir.
		// Renvoie le nombre de sommets restants, 0 si tout est hors du champ.
		int32 Decouper(const Champ &champ, NkVec3f (&points)[kSommetsMax], int32 nombre) {
			for (int32 plan = 0; plan < 5 && nombre > 0; ++plan) {
				NkVec3f garde[kSommetsMax];
				int32 n = 0;
				for (int32 i = 0; i < nombre; ++i) {
					const NkVec3f &a = points[i], &b = points[(i + 1) % nombre];
					const float32 da = Cote(plan, champ, a), db = Cote(plan, champ, b);
					if (da >= 0.f && n < kSommetsMax) garde[n++] = a;
					if ((da >= 0.f) != (db >= 0.f) && n < kSommetsMax) garde[n++] = a + (b - a) * (da / (da - db));
				}
				for (int32 i = 0; i < n; ++i) points[i] = garde[i];
				nombre = n;
			}
			return nombre;
		}

		// Du repere de l'oeil au pixel : on divise par la distance devant l'oeil.
		NkVec2f VersPixel(const Champ &c, const Zone &z, const NkVec3f &p) {
			const float32 tx = p.x / -p.z, ty = p.y / -p.z;
			return { z.x + (tx - c.gauche) / (c.droite - c.gauche) * z.largeur,
					 z.y + (c.haut - ty) / (c.haut - c.bas) * z.hauteur };
		}

		void Projeter(renderer::NkRender2D *r2d, const xr::NkXrView &oeil, const Champ &champ, const Zone &zone,
					  const Face &face) {
			if (face.unCote && face.normale.Dot(oeil.position - face.points[0]) <= 0.f) return;
			NkVec3f points[kSommetsMax];
			for (int32 i = 0; i < face.nombre; ++i) points[i] = VersOeil(oeil, face.points[i]);
			const int32 n = Decouper(champ, points, face.nombre);
			if (n < 3) return;
			// Le polygone est convexe : des triangles en eventail depuis le premier sommet suffisent.
			const NkVec2f origine = VersPixel(champ, zone, points[0]);
			for (int32 i = 1; i + 1 < n; ++i)
				r2d->FillTriangle(origine, VersPixel(champ, zone, points[i]), VersPixel(champ, zone, points[i + 1]),
								  face.couleur);
		}

		void AjouterBoite(const BoitePlacee &b, const Contenu &contenu, NkVector<Face> &faces) {
			const NkVec3f haut(0.f, 1.f, 0.f);
			for (int32 f = 0; f < 6; ++f) {
				const NkVec3f n = b.Normale(f);
				const NkVec3f milieu = b.centre + n * b.DemiSelon(f);
				// Les deux autres axes de la boite donnent les cotes de la face.
				const NkVec3f u = f < 2 ? b.avant * b.demi.z : b.droite * b.demi.x;
				const NkVec3f v = f < 2 || f > 3 ? haut * b.demi.y : b.avant * b.demi.z;
				NkVec4f couleur = Eclairer(b.couleur, milieu, n, contenu.cotes, contenu.lumiere);
				if (b.objet == contenu.objetVise) {
					couleur.x += (1.f - couleur.x) * 0.20f;
					couleur.y += (1.f - couleur.y) * 0.20f;
					couleur.z += (1.f - couleur.z) * 0.20f;
				}
				Face face = FaireQuadrilatere(milieu - u - v, milieu + u - v, milieu + u + v, milieu - u + v, couleur);
				face.unCote = true;
				face.normale = n;
				faces.PushBack(face);
			}
		}

	} // namespace

	Face FaireQuadrilatere(const NkVec3f &a, const NkVec3f &b, const NkVec3f &c, const NkVec3f &d,
						   const NkVec4f &couleur) {
		Face f;
		f.points[0] = a;
		f.points[1] = b;
		f.points[2] = c;
		f.points[3] = d;
		f.nombre = 4;
		f.couleur = couleur;
		return f;
	}

	NkVector<Regle> PlacerRegles(const Cotes &c) {
		// La regle est a 5 mm du mur ou du sol, pour ne pas se confondre avec lui.
		constexpr float32 e = 0.005f;
		const float32 g = -c.largeur / 2.f, av = -c.profondeur / 2.f, ar = c.profondeur / 2.f;
		const float32 porte = g + c.porteCoin, fenetre = c.FenetreDroite();
		NkVector<Regle> r;
		r.PushBack({ "porte, depuis le sol", { porte, 0.f, av + e }, { 0, 1, 0 }, { -1, 0, 0 } });
		r.PushBack({ "porte, depuis le coin", { g, 1.f, av + e }, { 1, 0, 0 }, { 0, 1, 0 } });
		r.PushBack({ "largeur de la porte", { porte, 1.f, av + e }, { 1, 0, 0 }, { 0, 1, 0 } });
		r.PushBack({ "fenetre, depuis le sol", { fenetre, 0.f, ar - e }, { 0, 1, 0 }, { 1, 0, 0 } });
		r.PushBack({ "hauteur de la fenetre", { fenetre, c.fenetreBas, ar - e }, { 0, 1, 0 }, { 1, 0, 0 } });
		r.PushBack({ "fenetre, depuis le coin", { g, c.fenetreBas - 0.06f, ar - e }, { 1, 0, 0 }, { 0, 1, 0 } });
		r.PushBack({ "coin droit, sur la largeur", { -g - 1.f, 1.f, av + e }, { 1, 0, 0 }, { 0, 1, 0 } });
		return r;
	}

	void PreparerImage(const Contenu &contenu, const NkVec3f &oeil, NkVector<Face> &faces) {
		faces.Clear();
		// Les murs d'abord. Une piece vue de l'interieur est convexe : un mur n'en cache pas un autre.
		for (usize i = 0; i < contenu.surfaces.Size(); ++i) {
			const Surface &s = contenu.surfaces[i];
			const NkVec3f milieu = (s.coins[0] + s.coins[2]) * 0.5f;
			NkVec3f normale = (s.coins[1] - s.coins[0]).Cross(s.coins[3] - s.coins[0]);
			normale = normale * (1.f / normale.Len());
			// La normale regarde vers le centre de la piece.
			if (normale.Dot(NkVec3f(0.f, contenu.cotes.hauteur * 0.5f, 0.f) - milieu) < 0.f) normale = normale * -1.f;
			NkVec4f couleur;
			if (s.exterieur) {
				// La vitre montre le ciel : sombre la nuit, clair le jour.
				const float32 j = 0.08f + 0.92f * contenu.lumiere.jour;
				couleur = { s.couleur.x * j, s.couleur.y * j, s.couleur.z * j, 1.f };
			} else {
				couleur = Eclairer(s.couleur, milieu, normale, contenu.cotes, contenu.lumiere);
			}
			faces.PushBack(FaireQuadrilatere(s.coins[0], s.coins[1], s.coins[2], s.coins[3], couleur));
		}

		NkVector<Tache> taches;
		ProjeterSoleil(contenu.cotes, contenu.lumiere, taches);
		for (usize i = 0; i < taches.Size(); ++i) {
			Face f;
			for (int32 k = 0; k < taches[i].nombre; ++k) f.points[k] = taches[i].points[k];
			f.nombre = taches[i].nombre;
			f.couleur = { 1.f, 0.93f, 0.70f, 0.55f * contenu.lumiere.jour };
			faces.PushBack(f);
		}

		for (usize i = 0; i < contenu.murales.Size(); ++i) faces.PushBack(contenu.murales[i]);

		// La regle : dix cases de 10 cm, une claire et une foncee en alternance.
		const NkVec4f clair = { 1.f, 0.85f, 0.10f, 1.f }, fonce = { 0.10f, 0.10f, 0.10f, 1.f };
		const Regle &regle = contenu.regle;
		for (int32 i = 0; i < 10; ++i) {
			const NkVec3f a = regle.debut + regle.direction * (0.1f * (float32)i);
			const NkVec3f b = regle.debut + regle.direction * (0.1f * (float32)(i + 1));
			const NkVec3f t = regle.travers * 0.05f;
			faces.PushBack(FaireQuadrilatere(a, b, b + t, a + t, i % 2 == 0 ? clair : fonce));
		}

		// Les objets sont dans la piece, donc devant les murs. Entre eux, il faut un ordre.
		NkVector<BoitePlacee> boites;
		NkVector<usize> ordre;
		PlacerBoites(contenu.objets, boites);
		TrierBoites(boites, oeil, ordre);
		for (usize i = 0; i < ordre.Size(); ++i) AjouterBoite(boites[ordre[i]], contenu, faces);
	}

	void DessinerOeil(renderer::NkRender2D *r2d, const xr::NkXrView &oeil, const Zone &zone, const NkVector<Face> &faces) {
		const Champ champ = LireChamp(oeil.fov);
		for (usize i = 0; i < faces.Size(); ++i) Projeter(r2d, oeil, champ, zone, faces[i]);
	}

	bool EstVisible(const xr::NkXrView &oeil, const Face &face) {
		NkVec3f points[kSommetsMax];
		for (int32 i = 0; i < face.nombre; ++i) points[i] = VersOeil(oeil, face.points[i]);
		return Decouper(LireChamp(oeil.fov), points, face.nombre) >= 3;
	}

	void DessinerRepere(renderer::NkRender2D *r2d, const xr::NkXrView &oeil, const Zone &zone, const NkVec3f &point,
						const NkVec4f &couleur) {
		// Sa taille grandit avec la distance : a l'ecran, il garde la meme.
		const float32 t = 0.012f * point.Distance(oeil.position);
		const NkVec3f d = oeil.orientation * NkVec3f(t, 0.f, 0.f), h = oeil.orientation * NkVec3f(0.f, t, 0.f);
		Projeter(r2d, oeil, LireChamp(oeil.fov), zone, FaireQuadrilatere(point - d, point - h, point + d, point + h, couleur));
	}

} // namespace poste
