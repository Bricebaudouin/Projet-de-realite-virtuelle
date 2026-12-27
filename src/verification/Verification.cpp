#include "Verification.h"

#include "../interaction/Deplacement.h"
#include "../interaction/Saisie.h"
#include "../interface/Reglages.h"
#include "../piece/Tri.h"

#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"

namespace poste {

	using math::NkVec3f;

	namespace {

		bool Proche(float32 a, float32 b, float32 marge) { return math::NkAbs(a - b) <= marge; }

		// Vise le milieu du dessus de l'objet depuis les yeux.
		Rayon Vers(const NkVec3f &yeux, const NkVec3f &point) {
			const NkVec3f d = point - yeux;
			return { yeux, d * (1.f / d.Len()) };
		}

	} // namespace

	bool Verifier(const Cotes &cotes, const NkVector<Surface> &surfaces, const NkVector<Objet> &depart,
				  const Recommandations &recommandations, const Lumiere &lumiere) {
		int32 fautes = 0;
		auto controle = [&](const char *nom, bool ok) {
			if (!ok) ++fautes;
			logger.Infof("[Verification] %-58s %s\n", nom, ok ? "OK" : "ECHEC");
		};

		controle("jalon 1 : la scene a les cotes mesurees, a 2 cm pres", VerifierPiece(cotes, surfaces));

		// Jalon 2 : les objets.
		controle("jalon 2 : au moins cinq objets lus dans des fichiers", depart.Size() >= 5);
		bool places = true;
		for (usize i = 0; i < depart.Size(); ++i) places = places && BienPlace(depart, i, cotes);
		controle("jalon 2 : aucun objet dans un mur ou dans un autre", places);

		NkVector<Objet> objets = depart;
		const usize souris = ChercherObjet(objets, "souris"), bureau = ChercherObjet(objets, "bureau");
		const usize chaise = ChercherObjet(objets, "chaise");
		if (souris == Objet::kSol || bureau == Objet::kSol || chaise == Objet::kSol) {
			controle("jalon 2 : la souris, le bureau et la chaise existent", false);
			return false;
		}
		const NkVec3f yeux(objets[chaise].position.x, cotes.yeuxHauteur, objets[chaise].position.z - 0.02f);
		NkVec3f place;
		float32 rotation = 0.f;
		PlaceObjet(objets, souris, place, rotation);
		NkVector<BoitePlacee> boites;
		PlacerBoites(objets, boites);
		controle("jalon 2 : le regard vers la souris designe la souris",
				 Viser(Vers(yeux, place + NkVec3f(0.f, 0.02f, 0.f)), cotes, boites, Objet::kSol).objet == souris);

		Saisie main;
		main.Prendre(objets, souris);
		main.Suivre(objets, Vers(yeux, NkVec3f(1.5f, 0.f, 0.8f)), cotes);
		controle("jalon 2 : la souris lachee loin du bureau tombe au sol",
				 main.Poser(objets, cotes) && objets[souris].support == Objet::kSol && objets[souris].position.y == 0.f);
		main.Prendre(objets, souris);
		objets[souris].position = NkVec3f(place.x, 0.9f, place.z);
		controle("jalon 2 : la souris lachee au-dessus du bureau se pose dessus",
				 main.Poser(objets, cotes) && objets[souris].support == bureau);
		main.Prendre(objets, chaise);
		objets[chaise].position = objets[bureau].position;
		controle("jalon 2 : la chaise ne peut pas entrer dans le bureau", !main.Poser(objets, cotes) && main.Tient());

		// Jalon 2 : la teleportation met les yeux au-dessus du point choisi.
		{
			Deplacement d;
			xr::NkXrView vue;
			vue.position = NkVec3f(0.2f, 1.2f, -0.1f);
			d.Pivoter(0.7f, vue.position);
			d.AllerA(NkVec3f(1.f, 0.f, 0.5f), vue.position);
			d.Appliquer(vue);
			controle("jalon 2 : la teleportation arrive au point vise",
					 Proche(vue.position.x, 1.f, 0.001f) && Proche(vue.position.z, 0.5f, 0.001f));
		}

		// Jalon 3 : le confort a la place de travail mesuree.
		objets = depart;
		Ecran ecran;
		controle("jalon 3 : l'ecran est trouve", TrouverEcran(objets, ecran));
		const Confort c = Evaluer(yeux, ecran, cotes, recommandations);
		controle("jalon 3 : 70 cm de l'oeil a l'ecran, comme mesure, a 2 cm pres", Proche(c.distance, 0.70f, 0.02f));
		controle("jalon 3 : le haut de l'ecran est a 90 cm du sol, a 2 cm pres", Proche(ecran.haut, 0.90f, 0.02f));
		controle("jalon 3 : l'ecran dos a la fenetre est signale", c.fenetre == Fenetre::DansLeDos && !c.fenetreOk);
		const float32 avant = LireHauteur(objets, Hauteur::Ecran);
		controle("jalon 3 : monter le bureau de 1 cm monte l'ecran de 1 cm",
				 Regler(objets, Hauteur::Bureau, 1) && Proche(LireHauteur(objets, Hauteur::Ecran) - avant, 0.01f, 0.0005f));
		// Le bureau tourne d'un quart de tour, loin de la fenetre, et l'ecran monte : tout doit passer au vert.
		{
			NkVector<Objet> bons = depart;
			bons[bureau].position = NkVec3f(1.4f, 0.f, -0.3f);
			bons[bureau].rotation = 90.f * 0.01745329f;
			const bool libre = BienPlace(bons, bureau, cotes) && Regler(bons, Hauteur::Ecran, 30);
			Ecran e;
			TrouverEcran(bons, e);
			NkVec3f assis = e.centre + e.normale * 0.60f;
			assis.y = cotes.yeuxHauteur;
			controle("jalon 3 : bien regle et de cote, le poste est juge bon",
					 libre && Evaluer(assis, e, cotes, recommandations).ToutVaBien());
		}
		Lumiere matin = lumiere, soir = lumiere;
		matin.heure = 8.f;
		matin.Calculer();
		soir.heure = 16.f;
		soir.Calculer();
		controle("jalon 3 : le soleil entre par la fenetre le matin, pas le soir",
				 matin.EntreParFenetre() && !soir.EntreParFenetre());

		// Jalon 4 : le tri dessine toutes les boites, une seule fois chacune.
		PlacerBoites(depart, boites);
		NkVector<usize> ordre;
		TrierBoites(boites, yeux, ordre);
		NkVector<int32> vues;
		for (usize i = 0; i < boites.Size(); ++i) vues.PushBack(0);
		for (usize i = 0; i < ordre.Size(); ++i) ++vues[ordre[i]];
		bool complet = ordre.Size() == boites.Size();
		for (usize i = 0; i < vues.Size(); ++i) complet = complet && vues[i] == 1;
		controle("jalon 4 : le tri garde toutes les boites", complet);

		// Jalon 5 : ce qui est relu est ce qui a ete ecrit.
		const char *fichier = "jalon-5/verification.txt";
		objets[bureau].position.x += 0.123f;
		objets[souris].rotation = 1.f;
		NkVector<Objet> relus = depart;
		float32 heure = 0.f, ecart = 0.f;
		NkString erreur;
		bool memes = Enregistrer(fichier, objets, 15.5f, 0.066f) && Reprendre(fichier, relus, heure, ecart, erreur) &&
					 Proche(heure, 15.5f, 0.001f) && Proche(ecart, 0.066f, 0.0001f);
		for (usize i = 0; memes && i < objets.Size(); ++i)
			memes = objets[i].support == relus[i].support && objets[i].position.Distance(relus[i].position) < 0.0001f &&
					Proche(objets[i].rotation, relus[i].rotation, 0.0001f) && Proche(objets[i].montee, relus[i].montee, 0.0001f);
		controle("jalon 5 : une sauvegarde relue redonne le meme poste", memes);

		NkFile::WriteAllText(fichier, "heure 10\nobjet souris bureau 0 pas_un_nombre 0 0\n");
		relus = depart;
		const bool refusee = !Reprendre(fichier, relus, heure, ecart, erreur);
		controle("jalon 5 : une sauvegarde abimee est refusee sans rien changer",
				 refusee && relus[souris].position.Distance(depart[souris].position) == 0.f && Proche(heure, 15.5f, 0.001f));
		NkFile::Delete(fichier);

		logger.Infof("[Verification] %d echec(s)\n", fautes);
		return fautes == 0;
	}

} // namespace poste
