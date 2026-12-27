// Le poste de travail : la piece, ses objets, la personne, et ce que font les touches.
#pragma once

#include "Options.h"
#include "interaction/Deplacement.h"
#include "interaction/Saisie.h"
#include "interaction/Tete.h"
#include "interface/Conseils.h"
#include "interface/Panneau.h"
#include "interface/Reglages.h"
#include "interface/Sons.h"
#include "piece/Dessin.h"

#include "NKEvent/NkKeyboardEvent.h"

namespace poste {

	class Poste {
		public:
			explicit Poste(const Options &options);

			// Lit tous les fichiers de donnees.
			bool Charger(NkString &erreur);
			bool Verifier() const;
			const Cotes &LesCotes() const { return mCotes; }

			void OuvrirSons();

			// Les gestes, declenches par le clavier ou par la manette.
			void Touche(NkKey touche);
			void PrendreOuPoser();
			void Teleporter();

			// Demande la pose et place la personne dans la piece. 'mainPose' : la manette, ou nullptr.
			bool Localiser(xr::NkXrSession *session, xr::NkXrTime instant, const xr::NkXrPose *mainPose);
			// L'angle entre la pose de l'image et celle d'un autre instant : ce que la prediction corrige.
			float32 EcartAvec(xr::NkXrSession *session, xr::NkXrTime instant) const;

			// Met a jour ce qui est tenu, le confort, le panneau et le son.
			void Avancer();
			void Dessiner(renderer::NkRender2D *r2d, float32 largeur, float32 hauteur);

		private:
			void Dire(const char *message) { mMessage = message; }
			void ReglerHauteur(Hauteur h, int32 cm);
			void ChangerHeure(float32 heures);
			void Sauver();
			void Relire();

			const Options mOptions;
			Cotes mCotes;
			NkVector<Surface> mSurfaces;
			NkVector<Objet> mObjets;
			Recommandations mRecommandations;
			Lumiere mLumiere;
			NkVector<Regle> mRegles;
			usize mRegle = 0;

			Tete mTete;
			Deplacement mDeplacement;
			Saisie mSaisie;
			xr::NkXrView mYeux[xr::NK_XR_EYE_COUNT];
			math::NkVec3f mTeteCasque; // la tete dans le repere du casque
			bool mPremiere = true;
			Rayon mRayon;
			Visee mVisee;

			Confort mConfort;
			bool mToutAllaitBien = false;
			Panneau mPanneau;
			Sons mSons;
			NkString mMessage;
	};

} // namespace poste
