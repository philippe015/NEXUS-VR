# Programme public de test NEXUS VR

## État des préversions

Au 29 novembre 2026, aucune release n’a été trouvée dans GitHub Releases. Le lien de téléchargement public n’est donc pas encore disponible.

- `v0.1.6-windows-test.1` : candidat staging préparé depuis l’installateur validé, SHA-256 `f546ba2f7cdfcff207817c19726140f88abed76e9a28bb5541f97519acce14de`. Les onze essais utilisateur Acer Nitro sont confirmés. Il manque la recette réelle hors ligne sur Windows 11 sans Unreal Engine ni Visual Studio. **Ne pas publier tant que ce passage n’est pas réussi et documenté.**
- `v0.1.7-vr-test.1` : pas encore construit. La publication exige le build C++ effectif, le cook/paquet et un smoke test réel de l’installateur. Les passages Meta Quest 3/OpenXR et SteamVR doivent rester déclarés en attente tant qu’ils n’ont pas eu lieu.

Chaque numéro de test est incrémenté si une version précédente a été publiée ou si une étiquette existe déjà. Les scripts refusent une étiquette existante et vérifient la branche ainsi que le commit source.

## Pièces de chaque release

- `NEXUS-VR-Setup.exe` — installateur Windows 11 x64, non signé, préversion expérimentale.
- `SHA256SUMS.txt` — empreinte vérifiable de l’EXE.
- `build-info.json` — tag, version, branche, commit, Unreal Engine, plateforme, configuration, statut expérimental et SHA-256.
- `RELEASE-NOTES.md` — installation, validation obtenue et essais non réalisés.

Pour v0.1.6, utiliser `main` et fournir les options `-DesktopTestPassed -OfflineTestPassed` seulement après les deux recettes réelles. Pour v0.1.7, utiliser `vr-0.1.7` et fournir `-CppBuildPassed -PackagedSmokeTestPassed` uniquement avec leurs preuves. Les builds sont limités à une action C++ simultanée par défaut.

## TEST CENTER et signalements automatiques

Le TEST CENTER présente le rapport JSON/TXT, l’anonymisation et la file locale. Les rapports d’incident se forment localement à partir des erreurs Unreal, crash récupérable, avertissements OpenXR/RHI, pertes de suivi des contrôleurs et métriques disponibles. Le joueur peut révoquer à tout moment l’option d’envoi; elle est désactivée par défaut. Sans consentement, les rapports restent dans `Saved/IncidentQueue`. La file est reprise au démarrage et retentée lorsque l’accès réseau revient.

Une activation explicite permet au client d’envoyer les rapports anonymisés uniquement sur un endpoint HTTPS configuré. Le service de référence est dans [`Services/report-api`](https://github.com/philippe015/NEXUS-VR/blob/vr-0.1.7/Services/report-api/README.md) : le jeton GitHub est un secret côté serveur, le Worker limite le débit et regroupe les incidents similaires avant création/commentaire d’une issue. Les issues GitHub sont publiques. Aucun endpoint n’est configuré, le service n’est pas déployé, le C++ n’est pas compilé et aucun test bout en bout n’a eu lieu. **Aucun rapport automatique n’est actuellement transmis.**

Les rapports peuvent inclure version du jeu et commit, carte, runtime XR signalé par Unreal (à confirmer auprès du runtime actif), contrôleurs, FPS/temps de frame, RAM, mémoire vidéo disponible par RHI, compteurs d’erreurs et événements expurgés. Toute mesure inconnue reste explicitement inconnue; les estimations ne valident pas une cadence casque. Les rapports se trouvent sous `Saved/TestReports` et `Saved/IncidentQueue`; ces répertoires restent hors Git.

## Triage des retours

1. Confirmer le tag/build-info et, si communiqué, comparer le SHA-256.
2. Séparer bureau, Meta Quest Link/Air Link, SteamVR et autre runtime; demander casque, contrôleurs, OS, matériel et pilote.
3. Ne traiter comme réussite que les cases et mesures étayées par une observation. Les valeurs FPS doivent indiquer méthode, durée et temps de trame.
4. Reproduire l’anomalie sur la même version, carte et étapes; distinguer défaut reproductible, limitation matérielle et observation subjective.
5. Ajouter un test de régression automatisable, corriger sur la branche appropriée, lancer les vérifications et publier une nouvelle préversion seulement après les validations requises.
6. Garder identifiants, jetons, chemins personnels et journaux complets hors de Git et des issues publiques.
