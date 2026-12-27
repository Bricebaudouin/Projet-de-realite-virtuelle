// VR-12, « Le poste de travail qui menage le dos ».
//
// Le programme ouvre la fenetre, la session de realite virtuelle et la carte graphique, puis
// fait tourner la boucle d'images. Ce que contient la piece est dans Poste.cpp.
// Sans casque, le simulateur du kit joue la tete (souris pour regarder, ZQSD pour marcher).
// Les touches et les options sont expliquees dans README.md.

#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKLogger/NkLog.h"
#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKTime/NkChrono.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKWindow/NKMain.h"

#include "Options.h"
#include "Poste.h"
#include "interface/Chronometre.h"

using namespace nkentseu;

static void ConfigurerApplication(NkAppData &d) { d.appName = "PosteVR12"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigurerApplication)

namespace {

	// Les boutons de la manette, declares par leur intention : le kit les relie au materiel.
	struct Manette {
		xr::NkXrActionHandle prendre, aller, viser;
		bool casque = false;

		void Declarer(xr::NkXrSession *session, bool avecCasque) {
			casque = avecCasque;
			if (!casque) return; // au clavier, les touches suffisent
			xr::NkXrActionSet jeu;
			prendre = jeu.CreateAction({ "prendre", xr::NkXrActionType::NK_XR_ACTION_BOOL, xr::NkXrActionUsage::NK_XR_USAGE_GRAB });
			aller = jeu.CreateAction({ "aller", xr::NkXrActionType::NK_XR_ACTION_BOOL, xr::NkXrActionUsage::NK_XR_USAGE_SELECT });
			viser = jeu.CreateAction({ "viser", xr::NkXrActionType::NK_XR_ACTION_POSE, xr::NkXrActionUsage::NK_XR_USAGE_AIM_POSE });
			session->AttachActionSet(jeu);
		}

		void Lire(xr::NkXrSession *session, poste::Poste &poste) const {
			if (!casque || !session->SyncActions()) return;
			xr::NkXrActionStateBool etat;
			// Prendre en serrant, poser en relachant : les deux sont un changement du bouton.
			if (session->GetActionStateBool(prendre, etat) && etat.changed) poste.PrendreOuPoser();
			if (session->GetActionStateBool(aller, etat) && etat.changed && etat.current) poste.Teleporter();
		}
	};

	// La boucle d'images. Renvoie le nombre d'images dont la pose a ete obtenue.
	uint64 Boucle(NkWindow &fenetre, xr::NkXrSession *session, bool casque, renderer::NkRenderer *rendu,
				  const poste::Options &options, poste::Poste &poste, poste::Chronometre &chrono) {
		Manette manette;
		manette.Declarer(session, casque);
		const float32 largeur = (float32)fenetre.GetSize().x, hauteur = (float32)fenetre.GetSize().y;

		NkChrono intervalle;
		uint64 images = 0, vues = 0;
		while (fenetre.IsOpen() && (options.images == 0 || images < options.images)) {
			NkEvent *ev = nullptr;
			while (NkEvents().PollEvent(ev)) {
				if (ev->As<NkWindowCloseEvent>() != nullptr) return vues;
				const NkKeyPressEvent *touche = ev->As<NkKeyPressEvent>();
				if (touche == nullptr) continue;
				if (touche->GetKey() == NkKey::NK_ESCAPE) return vues;
				poste.Touche(touche->GetKey());
			}
			xr::NkXrEvent evXr;
			while (session->PollEvent(evXr)) {
				if (evXr.type == xr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED &&
					evXr.state == xr::NkXrSessionState::NK_XR_STATE_READY)
					session->Begin();
			}

			xr::NkXrFrameState image;
			const bool enCours = session->WaitFrame(image);
			const float64 msIntervalle = intervalle.Reset().ToMilliseconds();
			NkChrono calcul;

			bool localise = false;
			float32 angle = 0.f;
			if (enCours) {
				session->BeginFrame();
				manette.Lire(session, poste);
				const xr::NkXrTime predit = image.predictedDisplayTime, moment = xr::NkXrSession::Now();
				const xr::NkXrTime instant = options.prediction ? predit : moment;
				xr::NkXrPose main;
				const bool mainVue = casque && session->LocateActionPose(
					manette.viser, xr::NkXrSpace(xr::NkXrSpaceType::NK_XR_SPACE_STAGE), instant, main);
				localise = poste.Localiser(session, instant, mainVue ? &main : nullptr);
				if (localise) {
					angle = poste.EcartAvec(session, options.prediction ? moment : predit);
					poste.Avancer();
				}
			}

			float64 msCalcul = 0.;
			if (rendu->BeginFrame()) {
				renderer::NkRender2D *r2d = rendu->GetRender2D();
				if (r2d != nullptr && localise) poste.Dessiner(r2d, largeur, hauteur);
				msCalcul = calcul.Elapsed().ToMilliseconds();
				rendu->Present(); // avant EndFrame : c'est Present qui envoie l'image
				rendu->EndFrame();
			}

			if (enCours) {
				xr::NkXrFrameEndInfo fin;
				fin.displayTime = image.predictedDisplayTime;
				session->EndFrame(fin);
			}
			++images;
			if (localise) {
				++vues;
				chrono.Ajouter(msCalcul, msIntervalle, angle);
			}
		}
		return vues;
	}

	// Ouvre la carte graphique et lance la boucle. Le resultat est le code de sortie du programme.
	int Lancer(NkWindow &fenetre, xr::NkXrSession *session, bool casque, const poste::Options &options,
			   poste::Poste &poste) {
		NkDeviceInitInfo init{};
		init.surface = fenetre.GetSurfaceDesc();
		init.width = fenetre.GetSize().x;
		init.height = fenetre.GetSize().y;
		NkIDevice *carte = NkDeviceFactory::CreateAutoDetect(init);
		if (carte == nullptr) {
			logger.Errorf("[Poste] aucune API graphique disponible\n");
			return 5;
		}
		const char *api = NkGraphicsApiName(init.api);
		logger.Infof("[Poste] API graphique : %s ; systeme XR : %s\n", api, session->GetSystemInfo().systemName);

		int code = 0;
		renderer::NkRenderer *rendu =
			renderer::NkRenderer::Create(carte, renderer::NkRendererConfig::For2D(init.api, init.width, init.height));
		if (rendu == nullptr || !rendu->Initialize()) {
			logger.Errorf("[Poste] le rendu n'a pas pu s'initialiser\n");
			code = 6;
		} else {
			poste::Chronometre chrono;
			if (Boucle(fenetre, session, casque, rendu, options, poste, chrono) == 0) code = 7;
			logger.Infof("[Temps] %s\n", chrono.Resume().CStr());
			const poste::Essai essai = { options.machine.CStr(), api, options.prediction, options.deuxYeux ? 2 : 1,
										 options.optimisation };
			if (options.machine.Size() > 0 && !chrono.Enregistrer(options.fichier.CStr(), essai))
				logger.Errorf("[Temps] rien n'a ete enregistre dans %s\n", options.fichier.CStr());
		}
		if (rendu != nullptr) renderer::NkRenderer::Destroy(rendu);
		NkDeviceFactory::Destroy(carte);
		return code;
	}

} // namespace

int nkmain(const NkEntryState &etat) {
	poste::Options options;
	NkString erreur;
	if (!poste::LireOptions(etat.args, options, erreur)) {
		logger.Errorf("[Poste] option incorrecte : %s (voir README.md)\n", erreur.CStr());
		return 1;
	}
	poste::Poste poste(options);
	if (!poste.Charger(erreur)) {
		logger.Errorf("[Poste] %s\n", erreur.CStr());
		return 2;
	}
	if (options.verifier) return poste.Verifier() ? 0 : 8;

	NkWindowConfig cfg;
	cfg.title = "VR-12, le poste de travail qui menage le dos";
	cfg.width = 1280;
	cfg.height = 640;
	cfg.centered = true;
	NkWindow fenetre(cfg);
	if (!fenetre.IsValid()) {
		logger.Errorf("[Poste] la fenetre n'a pas pu s'ouvrir\n");
		return 3;
	}

	xr::NkXrSessionDesc descXr;
	descXr.window = &fenetre;
	descXr.simulator.eyeHeightMeters = poste.LesCotes().yeuxHauteur; // la personne est assise
	xr::NkXrApplyEnvOverrides(descXr);								 // NK_XR_BACKEND=openxr pour un casque
	xr::NkXrSession *session = xr::NkXrSession::Create(descXr);
	if (session == nullptr) {
		logger.Errorf("[Poste] la session XR a ete refusee\n");
		return 4;
	}
	poste.OuvrirSons();
	const bool casque = descXr.backend == xr::NkXrBackendType::NK_XR_BACKEND_OPENXR;
	const int code = Lancer(fenetre, session, casque, options, poste);
	xr::NkXrSession::Destroy(session);
	return code;
}
