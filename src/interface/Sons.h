// Les sons places : le souffle de l'ordinateur et le signal du panneau.
#pragma once

#include "NKAudio/NkAudio.h"
#include "NKContainers/String/NkString.h"
#include "NKMath/NkVec.h"

namespace poste {

	using namespace nkentseu;

	class Sons {
		public:
			Sons() = default;
			Sons(const Sons &) = delete;
			Sons &operator=(const Sons &) = delete;
			~Sons() { Fermer(); }

			// Faux s'il n'y a pas de sortie audio ou si un fichier manque : le programme marche sans.
			bool Ouvrir(const char *souffle, const char *signal, NkString &erreur);
			void Fermer();

			// A chaque image : les oreilles suivent la tete, le souffle suit l'ordinateur.
			void Suivre(const math::NkVec3f &tete, const math::NkVec3f &devant, const math::NkVec3f &haut,
						const math::NkVec3f &ordinateur);
			// Un signal court, joue a l'endroit donne.
			void Signaler(const math::NkVec3f &lieu);
			void Couper(bool muet);
			bool Muet() const { return mMuet; }

		private:
			audio::AudioHandle Jouer(const audio::AudioSample &son, const math::NkVec3f &lieu, bool boucle, float32 volume);

			audio::AudioSample mSouffle, mSignal;
			audio::AudioHandle mVoix;
			bool mOuvert = false, mMuet = false;
	};

} // namespace poste
