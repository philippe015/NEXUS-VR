# NEXUS VR v0.1.7 — préparation VR

**Branche :** `vr-0.1.7` · **Moteur visé :** Unreal Engine 5.9.0 · **État :** SteamVR sur Quest 3 validé par le testeur sur test.2 et test.3. Test.4 et les cadences 72/90 Hz restent à vérifier.

Cette branche conserve le parcours bureau AZERTY de v0.1.6 et son installateur. Ne pas modifier les cartes `NexusCity` et `VRTest` pour ce travail. Tout essai Unreal qui exige une modification de niveau doit utiliser une carte de test neuve dans une copie du projet.

## Audit de la base existante

| Domaine | Déjà présent dans le code | À compléter ou à vérifier sur matériel |
|---|---|---|
| OpenXR / Quest Link / SteamVR | Plugin `OpenXR` activé, caméra HMD, `MotionControllerComponent` gauche/droite et source `RightAim`. | Détecter et consigner le runtime réellement actif; valider la session séparément avec Meta Quest Link puis SteamVR. Les manifestes présents ne prouvent pas le fonctionnement. |
| Mains et contrôleurs | Deux marqueurs sphériques attachés aux contrôleurs; pose distante et suivi de perte de tracking. | Remplacer les sphères par un modèle de main/contrôleur adapté au profil OpenXR ou garder un modèle neutre fiable. Vérifier l'orientation, la hauteur au sol et la visibilité en jeu. |
| Saisie physique | `PhysicsHandle`, portée, tag `NexusGrabbable`, contrôle d'autorité, libération si le suivi est perdu. | Vérifier les bindings de grip OpenXR pour les profils Quest Touch et SteamVR; tester les deux mains, collisions, relâchement et objets du pavillon. |
| Déplacements | Translation fluide optionnelle, rotation par crans, téléportation par visée droite avec contrôle pente/navmesh et position sûre. | Relier explicitement les options de confort à un réglage utilisateur; contrôler les transitions de tracking et l'accessibilité des zones du pavillon. |
| Portes et équipements | Le code de déplacement/saisie générique ne constitue pas une interaction porte ou équipement documentée. | Inventorier les acteurs réellement interactifs du pavillon; définir pour chacun proximité, action, retour visuel/sonore, état bloqué et reprise après sauvegarde. |
| AZERTY / souris | Les mappings clavier ZQSD et souris sont conservés et les 11 essais utilisateur v0.1.6 sont rapportés réussis. | Ajouter une non-régression après chaque changement de mapping XR. |
| Graphismes / confort | Réglages projet orientés rendu desktop, DX12 Windows, anticrénelage et éclairage; pas de profil de qualité VR validé. | Mesurer d'abord; produire des préréglages réversibles, contrôler résolution par œil, reprojection, latence, scintillement, lisibilité et confort. Ne pas activer Lumen/Nanite ou changer RHI sans mesure. |

Le générateur `Scripts/setup_vr_test.py` ajoute maintenant les sept actions aux profils `OculusTouch` et `ValveIndex` sans retirer les mappages existants. Un test statique a réussi et les clés ainsi que les profils sont confirmés dans les sources d'Unreal Engine 5.9. Le contexte d'entrée `.uasset` n'a pas encore été régénéré dans l'éditeur; les bindings en jeu restent donc à vérifier. Les marqueurs sont encore des sphères, sans modèle de main articulé. Le plugin OpenXR est le chemin commun recommandé par Unreal pour Meta Link et SteamVR; le plugin SteamVR historique ne doit pas être ajouté sans besoin de fonctionnalité spécifique. Voir la [documentation Epic OpenXR](https://dev.epicgames.com/documentation/unreal-engine/openxr-prerequisites-in-unreal-engine) et [SteamVR via Unreal](https://dev.epicgames.com/documentation/unreal-engine/developing-for-steamvr-in-unreal-engine).

## Parcours d'évolution

1. **Socle OpenXR reproductible** — noter moteur, commit, pilote, runtime actif, connexion Quest Link/Air Link, profil de contrôleur et journaux. Pas de changement de plugin concurrent.
2. **Présence des mains** — dissocier suivi (données OpenXR), représentation visuelle et interaction. Modèle neutre avec fallback visible; cacher seulement la main réellement non suivie.
3. **Locomotion de confort** — conserver rotation par crans par défaut; ajouter un mode rotation fluide seulement opt-in et configurable. Téléportation avec arc indicatif, destination valide/invalidée, limites de portée et hauteur capsule vérifiée.
4. **Saisie et pavillon 03** — critères par objet (prise main gauche/droite, maintien, collision, relâchement); interaction des portes et équipements sans détruire/écraser les acteurs de carte. Prototyper sur copie ou acteurs C++ dédiés.
5. **Qualité graphique** — établir une scène et une durée fixes; comparer des réglages un par un; maintenir le mode desktop distinct du preset VR.
6. **Mesure et confort** — enregistrer temps CPU/GPU/Frame et métriques runtime sur session stable; questionnaire inconfort, double vision, dérive hauteur et perte de tracking.

## Matrice de recette casque

| Passage | Runtime actif | Connexion | Carte | Résultat à consigner |
|---|---|---|---|---|
| A | Meta Quest Link OpenXR | Link USB | VRTest puis pavillon 03 | session, deux yeux, tête, mains, hauteur, interactions, log |
| B | Meta Quest Link OpenXR | Air Link | mêmes zones | mêmes mesures + stabilité réseau |
| C | SteamVR OpenXR | Quest via Steam Link/Link compatible, ou casque SteamVR disponible | VRTest puis pavillon 03 | runtime SteamVR confirmé, contrôleurs, erreurs, log |
| D | Runtime de comparaison | même connexion que A | scène fixe 10 min | Frame/Game/Draw/GPU, pics et percentiles, température/VRAM, confort |

Ne pas intervertir deux runtimes dans une même exécution. Capturer l'état du runtime avant le lancement et les journaux après fermeture. Epic indique `stat unit` pour différencier Frame/Game/Draw/GPU; compléter par l'outil de frame timing du runtime. La cible théorique est 13,89 ms à 72 Hz et 11,11 ms à 90 Hz. Une cadence n'est validée que si les mesures prolongées dans le casque le démontrent, sans déduire le taux d'images à partir d'un écran PC. Référence: [Epic XR performance](https://dev.epicgames.com/documentation/unreal-engine/xr-performance-and-profiling-in-unreal-engine) et [commandes stat](https://dev.epicgames.com/documentation/unreal-engine/stat-commands-in-unreal-engine).

## Capture de diagnostics

`Scripts/Collect-VRDiagnostics.ps1` collecte en lecture seule les versions Windows/moteur, CPU, GPU/driver, mémoire et espace disque si accessibles, température GPU via `nvidia-smi`, zones thermiques ACPI si exposées, manifeste du runtime OpenXR actif, processus NEXUS VR et journaux accessibles. Les mesures absentes sont signalées dans le rapport. La syntaxe du script est vérifiée; son exécution n'a pas été vérifiée dans cette session, car la stratégie PowerShell locale refuse le lancement de scripts. Ne pas contourner cette règle. Les rapports peuvent contenir des chemins personnels : garder le dossier de sortie local, l'examiner et retirer les données sensibles avant tout partage. Il ne change ni runtime, ni paramètres système, ni sauvegarde.

## État de l'intégration Unreal

MCP Unreal Engine 5.9.0 CL 60738873 répond sur `127.0.0.1:8000`; le projet actif dans le clone isolé et la carte `VRTest` sont confirmés. L’asset de mappings a été généré et inspecté. La compilation C++ reste en attente: `nvidia-smi` fournit la télémétrie GPU, mais les capteurs CPU/RAM exigés pour cette machine ne sont pas tous accessibles.

## Critères de sortie v0.1.7

- Meta Quest 3/Link et SteamVR/OpenXR testés et consignés séparément sur casque réel.
- Suivi tête/main, prise gauche/droite, locomotion, snap turn, téléportation, portes et équipements du pavillon testés; parcours bureau ZQSD/souris toujours fonctionnel.
- Logs sans erreurs XR/D3D12 bloquantes; incident et capture conservés si échec.
- 72 Hz mesurés sur le casque cible avant de fixer le premier objectif. 90 Hz reste un objectif distinct, non garanti.
- Aucun changement de carte originale; aucune publication ou nouvelle compilation lourde avant revue des résultats et capacité RAM/VRAM du PC.


## Avancement concret — 29 novembre 2026

- MCP Unreal Engine 5.9.0 CL 60738873 répond sur `127.0.0.1:8000`. Projet actif confirmé: copie isolée `.work/vr-0.1.7-mcp-gitclone`; carte active `VRTest`.
- `IMC_NexusVR` a été régénéré dans le clone, inspecté via `default_key_mappings`, dédoublonné et sauvegardé. Il contient 14 mappings uniques: sept actions OpenXR × Oculus Touch et Valve Index. L’asset vérifié a été promu dans la branche; SHA-256 `14F42F14B691A4B532015A37C94EB4405FF2C5BE68B85C1B4A76826BAAC61ABD`. Les empreintes de NexusCity et VRTest sont inchangées.
- Le personnage C++ reçoit des mains stylisées en volumes 3D, une fermeture visuelle des doigts synchronisée avec l’état de saisie réseau, et un arc de prévisualisation de téléportation avec validation de pente/navmesh et marqueur de destination. Le déplacement desktop AZERTY/souris reste dans les bindings.
- Tests statiques OpenXR et runtime: réussis. Le C++ n’a pas été compilé; pas de test PIE ou casque. Les mains ne sont pas des modèles articulés ni du hand tracking OpenXR.
- La géométrie présente de Nexus City/Pavillon 03 ne définit pas de portes ni équipements interactifs; aucun acteur de carte n’a été ajouté ou modifié. Il faut concevoir des portes sur une copie du niveau puis compiler et tester la contrainte physique.
- Les réglages de qualité VR et confort additionnels restent à implémenter. Aucun test Quest 3/SteamVR et aucune mesure 72/90 Hz n’a été effectué.
- `LocalMachine` PowerShell est `Restricted`. Les scripts n’ont pas été lancés par contournement. La lecture inline CIM/WMI/performance counters reste refusée dans cette session; `nvidia-smi` fournit GPU/VRAM/température GPU, tandis que la température CPU ne dispose pas d’une source accessible. En conséquence, aucune compilation C++ lourde n’a été démarrée.


## TEST CENTER et retours publics — 29 novembre 2026

Le menu TEST CENTER est ajouté au personnage en source : aperçu d’un rapport, anonymisation activée par défaut, runtime XR/suivi contrôleurs/prise, mesures accessibles et dernières lignes D3D12/OpenXR. Les exports manuels restent sous `Saved/TestReports`. L’option d’envoi automatique a été ajoutée, désactivée par défaut et révocable; son récepteur n’est pas encore déployé. Le formulaire public <https://github.com/philippe015/NEXUS-VR/issues/new/choose> reste manuel. Aucun jeton ne se trouve dans le jeu. Le clavier bureau utilise M, flèches haut/bas et Entrée. Le C++ n’a pas été compilé ni testé dans Unreal.

Le processus d’anomalies et les critères de release sont dans [PROGRAMME-TESTEURS.md](PROGRAMME-TESTEURS.md).

## Collecteur automatique — préparation, non validée

Un sous-système de rapports a été ajouté en source : collecte des erreurs Unreal et avertissements XR/RHI/contrôleurs, métriques FPS/RAM/VRAM disponibles, version/commit, sauvegarde JSON/TXT anonymisée, marqueur de session interrompue et file locale. L’envoi HTTPS est désactivé par défaut, révocable depuis TEST CENTER et ne s’exécute que si un endpoint est configuré. L’interface indique la file et le statut; les issues réceptrices sont publiques.

Le squelette Cloudflare Worker / Durable Object de `Services/report-api/` contient le secret GitHub uniquement côté serveur, une limite de fréquence et un regroupement par empreinte. Il n’est pas déployé, l’endpoint du jeu est vide et aucune transmission réelle n’a été testée. Le C++ n’est pas compilé. Le système ne doit pas être présenté comme opérationnel avant les tests client → HTTPS → service → issue de test et regroupement d’un doublon.


## Incident SteamVR / initialisation OpenXR tardive

Le 29 novembre 2026, l?utilisateur a signal? que le lancement en mode SteamVR laissait NEXUS VR sur l??cran PC avec un Quest 3. Le suivi public est [GitHub #1](https://github.com/philippe015/NEXUS-VR/issues/1).

L?audit source de `vr-0.1.7` a isol? trois d?fauts coh?rents avec le sympt?me : `PawnClientRestart()` calculait les contr?les bureau une seule fois; le collecteur arr?tait ses contr?les apr?s 30 secondes; le lanceur traitait le marqueur d??chec initial comme terminal. Le correctif en cours conserve les contr?les VR d?s que `-vr` est demand?, r??value l??tat OpenXR et la st?r?o ? chaque tick local, affiche un message si la st?r?o n?est pas active et laisse le collecteur/lanceur suivre un d?marrage tardif.

Tests statiques ex?cut?s : contr?les de non-r?gression OpenXR/VR, bindings Touch/Valve Index, AZERTY, Test Center et rapports anonymis?s : r?ussis. **Compilation UE 5.9, paquet et lancement r?el non v?rifi?s** : m?moire disponible 1,49 Gio/15,69 (90 % utilis?e; m?moire virtuelle disponible 3,43 Gio), GPU RTX 4060 Laptop 47 ?C et VRAM 6 240/8 188 Mio; CPU et temp?rature CPU non accessibles. La marge m?moire est trop basse pour compiler en s?curit?. L?ex?cutable install? par l?utilisateur, sa ligne de commande et ses journaux ne sont pas pr?sents; le lien causal avec cette build pr?cise reste ? confirmer. Aucun essai SteamVR, OpenXR ou Quest 3 n?est d?clar? r?ussi.

## Retour utilisateur sur v0.1.7-vr-test.1

Sur Acer Nitro et Meta Quest 3, le testeur a confirm? le rendu dans le casque via Meta Quest Link, la reconnaissance des contr?leurs, la rotation et la t?l?portation. Le joystick gauche ne permettait pas de se d?placer normalement. SteamVR n?a pas lanc? le jeu dans le casque.

Sur ce poste, SteamVR d?tectait le casque via son pilote Oculus. Le runtime OpenXR Windows 64 bits d?signait Meta Quest Link, sans surcharge XR_RUNTIME_JSON h?rit?e. Le lanceur test.1 rejetait le mode choisi quand le manifeste configur? appartenait ? l?autre runtime. Aucun ?chec Unreal attribuable ? un lancement SteamVR n?a ?t? retrouv? dans les journaux consult?s. Les messages de liaisons du client Steam ne d?crivent pas les liaisons du jeu.

Le candidat test.2 active le d?placement continu par d?faut. Le r?glage Locomotion VR, accessible dans le menu ouvert avec B, conserve le choix entre le stick gauche avec t?l?portation disponible et la t?l?portation seule. Le d?placement suit le cap du casque, avec un seuil de 20 % sur chaque axe. Le lanceur transmet le manifeste du mode choisi uniquement au processus du jeu. Aucun changement du registre Windows. Le lancement SteamVR, les axes, les diagonales, le retour au neutre et la persistance de la pr?f?rence restent ? valider physiquement.

## Validation physique de v0.1.7-vr-test.2

L?utilisateur a confirm? sur Acer Nitro et Meta Quest 3 que SteamVR fonctionne dans le casque. Il a valid? le d?placement continu, la rotation, la t?l?portation et la saisie des objets. Une anomalie temporaire de la main droite avec un tonneau a disparu apr?s une r?initialisation via le menu. Le journal de la session confirme SteamVR/OpenXR 2.18.4 et le rendu st?r?o actif. Il ne permet pas d?identifier la cause du blocage de saisie.

Test.2 reste la pr?version de r?f?rence valid?e physiquement. Le correctif test.3 traite les ?tats de prise d?synchronis?s d?tect?s dans le code. Il lib?re la prise si le suivi ou la simulation physique du composant est perdu, contr?le le retour au neutre m?me si un ?v?nement de rel?chement manque, puis attend un nouvel appui. La main reprend son affichage au retour du suivi. La limitation de fr?quence des appels distants reste active. L?essai physique test.3 reste ? faire, notamment saisir et rel?cher plusieurs fois le tonneau avec la main droite et perdre puis retrouver temporairement le suivi avec chaque main.

## Orientation SteamVR permanente et candidat test.4

Le testeur confirme que test.3 fonctionne sur son Quest 3 via SteamVR. Le tonneau peut encore provoquer une anomalie momentanée de la main droite qui disparaît d’elle-même et ne gêne plus la partie. La session a initialisé SteamVR/OpenXR 2.18.4. Les logs disponibles indiquent une perte de suivi des deux mains à la fin de la session et ne permettent pas d’attribuer l’incident du tonneau à cette perte.

SteamVR devient l’unique runtime VR officiellement ciblé via OpenXR et Unreal Engine 5.9.0. Le mode écran reste disponible. Le lanceur sélectionne SteamVR pour le processus du jeu et lit le registre sans l’écrire. Quest/Touch reste pris en charge en passant par SteamVR; Valve Index, HTC Vive, Pico et Pimax passent par une recette par matériel et profils exposés. Aucun de ces quatre matériels n’est déclaré validé. Aucun objectif 72/90 Hz n’est déclaré atteint.

Test.4 introduit une première génération de gants articulés instanciés en C++, avec cinq doigts et un poignet issu du suivi du contrôleur. Leur géométrie est une composition originale utilisant un maillage de base redistribué par Unreal avec le jeu. La pression de grip pilote la flexion; l’index exploite une gâchette si le runtime expose sa valeur, avec pose simulée sinon. La prise utilise le point de collision proche et conserve l’orientation initiale. La seconde main peut assister la rotation d’un objet sans créer un deuxième PhysicsHandle sur celui-ci. Un balayage du point de prise limite sa traversée des surfaces statiques, sans garantie de non-pénétration de la géométrie entière. Les vibrations courtes sont envoyées en local si le contrôleur répond aux commandes haptiques. Les composants masqués, la perte de suivi et l’invalidation de la simulation sont distingués dans le journal.

Le composant NexusGripInteraction permet de connecter un bouton ou un équipement par Blueprint. La saisie des battants physiques conserve la convention NexusInteractableDoor. Les portes, poignées, boutons et équipements des cartes devront être câblés et essayés individuellement. Un maillage anatomique skinné de production, la validation des cinq familles de casques et les mesures de performance restent des chantiers ultérieurs. Test.4 devra être essayé physiquement avec le tonneau, les prises successives des deux mains et l’haptique avant de conclure sur l’anomalie.
