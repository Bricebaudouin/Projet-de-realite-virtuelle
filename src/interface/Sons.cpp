#include "Sons.h"

namespace poste {

	using audio::AudioEngine;
	using audio::AudioLoader;
	using math::NkVec3f;

	namespace {
		constexpr float32 kVolumeSouffle = 0.35f;
	}

	bool Sons::Ouvrir(const char *souffle, const char *signal, NkString &erreur) {
		mSouffle = AudioLoader::Load(souffle);
		mSignal = AudioLoader::Load(signal);
		if (!mSouffle.IsValid() || !mSignal.IsValid()) {
			erreur = NkString::Format("son illisible : %s", mSouffle.IsValid() ? signal : souffle);
			Fermer();
			return false;
		}
		AudioEngine &moteur = AudioEngine::Instance();
		if (!moteur.Initialize()) {
			erreur = "pas de sortie audio";
			Fermer();
			return false;
		}
		mOuvert = true;
		mVoix = Jouer(mSouffle, NkVec3f(), true, kVolumeSouffle);
		return true;
	}

	void Sons::Fermer() {
		// Le moteur lit les echantillons : on l'arrete avant de les liberer.
		if (mOuvert) AudioEngine::Instance().Shutdown();
		mOuvert = false;
		if (mSouffle.IsValid()) AudioLoader::Free(mSouffle);
		if (mSignal.IsValid()) AudioLoader::Free(mSignal);
		mSouffle = audio::AudioSample();
		mSignal = audio::AudioSample();
	}

	audio::AudioHandle Sons::Jouer(const audio::AudioSample &son, const NkVec3f &lieu, bool boucle, float32 volume) {
		audio::VoiceParams p;
		p.volume = volume;
		p.looping = boucle;
		p.source3d.positional = true;
		// Le placement se fait par la balance entre les deux oreilles et par la distance. Le modele de
		// tete du kit 1.1.0 (GenerateSyntheticHrtf) a ete essaye : il sort le meme son des deux cotes.
		p.source3d.useDoppler = false; // une teleportation ne doit pas changer la hauteur du son
		p.source3d.minDistance = 0.5f;
		p.source3d.maxDistance = 8.f;
		p.source3d.position[0] = lieu.x;
		p.source3d.position[1] = lieu.y;
		p.source3d.position[2] = lieu.z;
		return AudioEngine::Instance().Play(son, p);
	}

	void Sons::Suivre(const NkVec3f &tete, const NkVec3f &devant, const NkVec3f &haut, const NkVec3f &ordinateur) {
		if (!mOuvert) return;
		AudioEngine &moteur = AudioEngine::Instance();
		moteur.SetListenerPosition(tete.x, tete.y, tete.z);
		moteur.SetListenerOrientation(devant.x, devant.y, devant.z, haut.x, haut.y, haut.z);
		moteur.SetSourcePosition(mVoix, ordinateur.x, ordinateur.y, ordinateur.z);
	}

	void Sons::Signaler(const NkVec3f &lieu) {
		if (mOuvert && !mMuet) Jouer(mSignal, lieu, false, 0.6f);
	}

	void Sons::Couper(bool muet) {
		mMuet = muet;
		if (mOuvert) AudioEngine::Instance().SetVolume(mVoix, muet ? 0.f : kVolumeSouffle);
	}

} // namespace poste
