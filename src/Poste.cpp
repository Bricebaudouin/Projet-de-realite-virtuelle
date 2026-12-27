#include "Poste.h"

#include "verification/Verification.h"

#include "NKLogger/NkLog.h"

namespace poste {

	using math::NkVec3f;

	namespace {
		constexpr const char *kObjets = "jalon-2/objets.txt";
		constexpr const char *kRecommandations = "jalon-3/recommandations.txt";
		constexpr const char *kLumiere = "jalon-3/lumiere.txt";
		constexpr const char *kSouffle = "jalon-3/sons/souffle.wav";
		constexpr const char *kSignal = "jalon-3/sons/signal.wav";
		constexpr const char *kSauvegarde = "jalon-5/sauvegarde.txt";
		constexpr float32 kPas = 30.f * 0.01745329f; // un pivot de 30 degres

		NkVec3f Milieu(const xr::NkXrView (&yeux)[xr::NK_XR_EYE_COUNT]) {
			return (yeux[0].position + yeux[1].position) * 0.5f;
		}
	} // namespace

	Poste::Poste(const Options &options) : mOptions(options), mTete(options.ecartMm / 1000.f), mPanneau(NkVec3f()) {}

	bool Poste::Charger(NkString &erreur) {
		if (!LireCotes(mOptions.piece.CStr(), mCotes, erreur) || !LireObjets(kObjets, mObjets, erreur) ||
			!LireRecommandations(kRecommandations, mRecommandations, erreur) || !LireLumiere(kLumiere, mLumiere, erreur))
			return false;
		// Le poste de travail a besoin de ces trois objets.
		for (const char *nom : { "chaise", "bureau", "ordinateur" }) {
			if (ChercherObjet(mObjets, nom) != Objet::kSol) continue;
			erreur = NkString::Format("%s : l'objet « %s » manque", kObjets, nom);
			return false;
		}
		if (mOptions.heure >= 0.f) {
			mLumiere.heure = mOptions.heure;
			mLumiere.Calculer();
		}
		mSurfaces = ConstruirePiece(mCotes);
		mRegles = PlacerRegles(mCotes);
		mRegle = (usize)mOptions.regle % mRegles.Size();
		// Le panneau est au mur, au-dessus de l'ordinateur, plus haut que l'ecran ne peut monter d'habitude.
		Ecran ecran;
		TrouverEcran(mObjets, ecran);
		mPanneau = Panneau(NkVec3f(ecran.centre.x, 1.45f, -mCotes.profondeur * 0.5f + 0.005f));
		Dire("G : PRENDRE  T : ALLER  F : S'ASSEOIR");
		if (mOptions.reprendre) Relire();
		return true;
	}

	bool Poste::Verifier() const { return poste::Verifier(mCotes, mSurfaces, mObjets, mRecommandations, mLumiere); }

	void Poste::OuvrirSons() {
		NkString erreur;
		if (!mSons.Ouvrir(kSouffle, kSignal, erreur)) logger.Warnf("[Sons] le programme continue sans son : %s\n", erreur.CStr());
	}

	void Poste::Touche(NkKey touche) {
		switch (touche) {
			case NkKey::NK_G: PrendreOuPoser(); break;
			case NkKey::NK_T: Teleporter(); break;
			case NkKey::NK_F: mDeplacement.Asseoir(mObjets[ChercherObjet(mObjets, "chaise")], mTeteCasque); break;
			case NkKey::NK_V: mSaisie.Tourner15(mObjets); break;
			case NkKey::NK_X: mDeplacement.Pivoter(kPas, mTeteCasque); break;
			case NkKey::NK_B: mDeplacement.Pivoter(-kPas, mTeteCasque); break;
			case NkKey::NK_NUM1: ReglerHauteur(Hauteur::Chaise, -1); break;
			case NkKey::NK_NUM2: ReglerHauteur(Hauteur::Chaise, 1); break;
			case NkKey::NK_NUM3: ReglerHauteur(Hauteur::Bureau, -1); break;
			case NkKey::NK_NUM4: ReglerHauteur(Hauteur::Bureau, 1); break;
			case NkKey::NK_NUM5: ReglerHauteur(Hauteur::Ecran, -1); break;
			case NkKey::NK_NUM6: ReglerHauteur(Hauteur::Ecran, 1); break;
			case NkKey::NK_NUM7: ChangerHeure(-0.5f); break;
			case NkKey::NK_NUM8: ChangerHeure(0.5f); break;
			case NkKey::NK_EQUALS:
			case NkKey::NK_NUMPAD_ADD: mTete.ReglerEcart(mTete.Ecart() + 0.001f); break;
			case NkKey::NK_MINUS:
			case NkKey::NK_NUMPAD_SUB: mTete.ReglerEcart(mTete.Ecart() - 0.001f); break;
			case NkKey::NK_R:
				mRegle = (mRegle + 1) % mRegles.Size();
				logger.Infof("[Regle] %s\n", mRegles[mRegle].lieu);
				break;
			case NkKey::NK_M: mSons.Couper(!mSons.Muet()); break;
			case NkKey::NK_F5: Sauver(); break;
			case NkKey::NK_F9: Relire(); break;
			default: break;
		}
	}

	void Poste::PrendreOuPoser() {
		if (mSaisie.Tient()) {
			Dire(mSaisie.Poser(mObjets, mCotes) ? "OBJET POSE" : "PLACE OCCUPEE : POSEZ AILLEURS");
		} else if (mVisee.objet != Objet::kSol) {
			mSaisie.Prendre(mObjets, mVisee.objet);
			Dire("G : POSER   V : TOURNER");
		} else {
			Dire("VISEZ UN OBJET POUR LE PRENDRE");
		}
	}

	void Poste::Teleporter() {
		NkVector<BoitePlacee> boites;
		PlacerBoites(mObjets, boites);
		if (mVisee.sol && PlaceLibre(mVisee.point, mCotes, boites)) mDeplacement.AllerA(mVisee.point, mTeteCasque);
		else Dire("VISEZ UN ENDROIT LIBRE DU SOL");
	}

	void Poste::ReglerHauteur(Hauteur h, int32 cm) {
		if (!Regler(mObjets, h, cm)) Dire("LIMITE DU REGLAGE ATTEINTE");
	}

	void Poste::ChangerHeure(float32 heures) {
		mLumiere.heure += heures;
		if (mLumiere.heure < 0.f) mLumiere.heure += 24.f;
		if (mLumiere.heure >= 24.f) mLumiere.heure -= 24.f;
		mLumiere.Calculer();
	}

	void Poste::Sauver() {
		if (mSaisie.Tient()) Dire("POSEZ D'ABORD L'OBJET");
		else Dire(Enregistrer(kSauvegarde, mObjets, mLumiere.heure, mTete.Ecart()) ? "POSTE SAUVEGARDE" : "SAUVEGARDE IMPOSSIBLE");
	}

	void Poste::Relire() {
		if (mSaisie.Tient()) {
			Dire("POSEZ D'ABORD L'OBJET");
			return;
		}
		float32 ecart = mTete.Ecart();
		NkString erreur;
		if (!Reprendre(kSauvegarde, mObjets, mLumiere.heure, ecart, erreur)) {
			logger.Warnf("[Sauvegarde] %s\n", erreur.CStr());
			Dire("PAS DE SAUVEGARDE LISIBLE");
			return;
		}
		mTete.ReglerEcart(ecart);
		mLumiere.Calculer();
		Dire("POSTE REPRIS");
	}

	bool Poste::Localiser(xr::NkXrSession *session, xr::NkXrTime instant, const xr::NkXrPose *mainPose) {
		if (!mTete.Localiser(session, instant, mYeux)) return false;
		mTeteCasque = Milieu(mYeux);
		const Objet &chaise = mObjets[ChercherObjet(mObjets, "chaise")];
		if (mPremiere) {
			mDeplacement.Asseoir(chaise, mTeteCasque);
			mPremiere = false;
		}
		mDeplacement.SuivreChaise(chaise);
		for (xr::NkXrView &oeil : mYeux) mDeplacement.Appliquer(oeil);

		xr::NkXrView vise = mYeux[0];
		vise.position = Milieu(mYeux);
		if (mainPose != nullptr) {
			vise.position = mainPose->position;
			vise.orientation = mainPose->orientation;
			mDeplacement.Appliquer(vise);
		}
		mRayon = { vise.position, xr::NkXrForward(vise.orientation) };
		return true;
	}

	float32 Poste::EcartAvec(xr::NkXrSession *session, xr::NkXrTime instant) const {
		xr::NkXrView autre[xr::NK_XR_EYE_COUNT];
		if (!mTete.Localiser(session, instant, autre)) return 0.f;
		mDeplacement.Appliquer(autre[0]);
		return AngleEntre(mYeux[0], autre[0]);
	}

	void Poste::Avancer() {
		mSaisie.Suivre(mObjets, mRayon, mCotes);
		NkVector<BoitePlacee> boites;
		PlacerBoites(mObjets, boites);
		mVisee = Viser(mRayon, mCotes, boites, mSaisie.Tenu());

		const NkVec3f tete = Milieu(mYeux);
		Ecran ecran;
		TrouverEcran(mObjets, ecran);
		mConfort = Evaluer(tete, ecran, mCotes, mRecommandations);
		// Le signal vient de l'ecran, une seule fois, quand le poste devient bon.
		const bool bien = mConfort.ToutVaBien();
		if (bien && !mToutAllaitBien) mSons.Signaler(ecran.centre);
		mToutAllaitBien = bien;

		mSons.Suivre(tete, xr::NkXrForward(mYeux[0].orientation), xr::NkXrUp(mYeux[0].orientation), ecran.centre);

		mPanneau.Ecrire(Rediger(mConfort, mRecommandations,
								{ LireHauteur(mObjets, Hauteur::Chaise), LireHauteur(mObjets, Hauteur::Bureau),
								  LireHauteur(mObjets, Hauteur::Ecran), mTete.Ecart(), mLumiere.heure,
								  mLumiere.EntreParFenetre(), mMessage }));
	}

	void Poste::Dessiner(renderer::NkRender2D *r2d, float32 largeur, float32 hauteur) {
		const uint32 nombre = mOptions.deuxYeux ? xr::NK_XR_EYE_COUNT : 1u;
		const float32 demi = largeur * 0.5f;
		const math::NkVec4f repere = mVisee.objet != Objet::kSol ? math::NkVec4f(1.f, 0.6f, 0.1f, 1.f)
																: math::NkVec4f(0.2f, 0.9f, 0.9f, 1.f);
		// L'optimisation du jalon 4, en deux gestes :
		//  - le panneau compte des centaines de petits rectangles : hors du champ, on ne les parcourt pas ;
		//  - l'eclairage et le tri sont faits une seule fois, depuis le milieu des yeux.
		const NkVector<Face> &panneau = mPanneau.Faces();
		bool panneauVisible = !mOptions.optimisation;
		for (uint32 i = 0; i < nombre && !panneauVisible; ++i) panneauVisible = EstVisible(mYeux[i], panneau[0]);
		const NkVector<Face> rien;
		const Contenu contenu = { mCotes,		   mSurfaces,		mObjets, mLumiere, panneauVisible ? panneau : rien,
								  mRegles[mRegle], mSaisie.Tient() ? mSaisie.Tenu() : mVisee.objet };

		NkVector<Face> faces;
		if (mOptions.optimisation) PreparerImage(contenu, Milieu(mYeux), faces);
		for (uint32 i = 0; i < nombre; ++i) {
			const Zone zone = { demi * (float32)i, 0.f, demi, hauteur };
			if (!mOptions.optimisation) PreparerImage(contenu, mYeux[i].position, faces);
			DessinerOeil(r2d, mYeux[i], zone, faces);
			DessinerRepere(r2d, mYeux[i], zone, mVisee.point, repere);
		}
	}

} // namespace poste
