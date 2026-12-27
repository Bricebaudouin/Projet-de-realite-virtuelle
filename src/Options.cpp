#include "Options.h"

namespace poste {

	bool LireOptions(const NkVector<NkString> &args, Options &o, NkString &erreur) {
		// Selon le systeme, le premier argument peut etre le nom du programme : on part du premier « -- ».
		usize i = 0;
		while (i < args.Size() && args[i].Find("--") != 0) ++i;
		for (; i < args.Size(); ++i) {
			const NkString &nom = args[i];
			erreur = nom;
			if (nom == "--sans-prediction") { o.prediction = false; continue; }
			if (nom == "--un-oeil") { o.deuxYeux = false; continue; }
			if (nom == "--sans-optimisation") { o.optimisation = false; continue; }
			if (nom == "--reprendre") { o.reprendre = true; continue; }
			if (nom == "--verifier") { o.verifier = true; continue; }

			if (i + 1 >= args.Size()) return false;
			const NkString &valeur = args[++i];
			bool ok = true;
			if (nom == "--piece") o.piece = valeur;
			else if (nom == "--mesure") o.machine = valeur;
			else if (nom == "--fichier") o.fichier = valeur;
			else if (nom == "--images") ok = valeur.ToUInt64(o.images);
			else if (nom == "--regle") ok = valeur.ToUInt64(o.regle);
			else if (nom == "--ecart") ok = valeur.ToFloat(o.ecartMm);
			else if (nom == "--heure") ok = valeur.ToFloat(o.heure) && o.heure >= 0.f && o.heure < 24.f;
			else ok = false;
			if (!ok) return false;
		}
		return true;
	}

} // namespace poste
