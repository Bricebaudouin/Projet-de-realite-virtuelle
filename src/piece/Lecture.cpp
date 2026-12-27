#include "Lecture.h"

#include "NKFileSystem/NkFile.h"

namespace poste {

	bool LigneTexte::Nombre(usize indice, float32 &valeur) const {
		return indice < mots.Size() && mots[indice].ToFloat(valeur);
	}

	NkString LigneTexte::Refus(const char *chemin) const {
		return NkString::Format("%s, ligne %d : « %s » inconnu ou valeur incorrecte", chemin, numero, mots[0].CStr());
	}

	bool LireFichier(const char *chemin, NkVector<LigneTexte> &lignes, NkString &erreur) {
		if (!NkFile::Exists(chemin)) {
			erreur = NkString::Format("fichier introuvable : %s", chemin);
			return false;
		}
		const NkString texte = NkFile::ReadAllText(chemin);
		LigneTexte ligne;
		ligne.numero = 1;
		NkString mot;
		bool commentaire = false;
		// On passe une fois de plus que la taille, pour fermer la derniere ligne.
		for (usize i = 0; i <= texte.Size(); ++i) {
			const char c = i < texte.Size() ? texte[i] : '\n';
			if (c == '#') commentaire = true;
			const bool separe = c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '#';
			if (!separe && !commentaire) {
				mot += c;
				continue;
			}
			if (mot.Size() > 0) {
				ligne.mots.PushBack(mot);
				mot = NkString();
			}
			if (c == '\n') {
				if (ligne.mots.Size() > 0) lignes.PushBack(ligne);
				ligne.mots.Clear();
				++ligne.numero;
				commentaire = false;
			}
		}
		return true;
	}

} // namespace poste
