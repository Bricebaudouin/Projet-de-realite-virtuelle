#include "Chronometre.h"

#include "NKFileSystem/NkFile.h"
#include "NKTime/NkDate.h"

namespace poste {

	void Chronometre::Ajouter(float64 calcul, float64 intervalle, float64 anglePrediction) {
		if (++mVues <= kImagesIgnorees) return;
		++mComptees;
		mCalcul.Ajouter(calcul);
		mIntervalle.Ajouter(intervalle);
		mAngle.Ajouter(anglePrediction);
	}

	NkString Chronometre::Resume() const {
		return NkString::Format("%llu images comptees ; calcul moyen %.3f ms, pire %.3f ms ; intervalle moyen %.3f ms, "
								"pire %.3f ms ; prediction : %.3f degres en moyenne, %.3f au pire",
								(unsigned long long)mComptees, Moyenne(mCalcul), mCalcul.pire, Moyenne(mIntervalle),
								mIntervalle.pire, Moyenne(mAngle), mAngle.pire);
	}

	bool Chronometre::Enregistrer(const char *chemin, const Essai &e) const {
		if (mComptees == 0) return false;
		if (!NkFile::Exists(chemin) &&
			!NkFile::WriteAllText(chemin, "date;machine;api;prediction;yeux;optimisation;images;calcul_moyen_ms;calcul_pire_ms;"
										  "intervalle_moyen_ms;intervalle_pire_ms;angle_moyen_deg;angle_pire_deg\n"))
			return false;
		const NkDate jour = NkDate::GetCurrent();
		const NkString ligne = NkString::Format(
			"%04d-%02d-%02d;%s;%s;%s;%d;%s;%llu;%.3f;%.3f;%.3f;%.3f;%.3f;%.3f\n", jour.GetYear(), jour.GetMonth(), jour.GetDay(),
			e.machine, e.api, e.prediction ? "oui" : "non", e.yeux, e.optimisation ? "oui" : "non", (unsigned long long)mComptees, Moyenne(mCalcul), mCalcul.pire,
			Moyenne(mIntervalle), mIntervalle.pire, Moyenne(mAngle), mAngle.pire);
		return NkFile::AppendAllText(chemin, ligne.CStr());
	}

} // namespace poste
