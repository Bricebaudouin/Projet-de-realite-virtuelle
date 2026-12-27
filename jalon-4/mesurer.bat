@echo off
rem Jalon 4 : mesure ce que coute le deuxieme oeil, puis l'optimisation avant et apres.
rem A lancer depuis la racine du projet, apres la construction :  jalon-4\mesurer.bat NOM
rem NOM designe la machine ou la personne, sans espace. Les lignes s'ajoutent a jalon-4\mesures.csv.
if "%~1"=="" (echo Donnez un nom : jalon-4\mesurer.bat NOM & exit /b 1)
set EXE=Build\Bin\Release-Windows\Poste\Poste.exe
if not exist %EXE% (echo %EXE% introuvable : lancez d'abord jenga build --config Release & exit /b 1)
rem La tete est figee, assise et tournee vers l'ecran : les series voient toutes la meme image.
set NK_XR_SIM_POSE=0,-35,0,1.2,0
for %%T in (1 2 3) do (
	%EXE% --images 600 --mesure %~1 --fichier jalon-4\mesures.csv
	%EXE% --images 600 --mesure %~1 --fichier jalon-4\mesures.csv --sans-optimisation
	%EXE% --images 600 --mesure %~1 --fichier jalon-4\mesures.csv --un-oeil
	%EXE% --images 600 --mesure %~1 --fichier jalon-4\mesures.csv --un-oeil --sans-optimisation
)
set NK_XR_SIM_POSE=
type jalon-4\mesures.csv
