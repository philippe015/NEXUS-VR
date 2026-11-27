# NDN v0.1.5-dev — reprise volontaire de l'hébergement

Statut : sources expérimentales publiées, non compilées sous Unreal Engine et non testées sur deux casques. Cette version ne réalise pas de migration automatique.

## Périmètre
Le point de reprise versionné comprend un identifiant unique de transfert, une date UTC, la position du client volontaire et les trois objets physiques de VRTest (transformations, formes et masses). Les vitesses, contraintes de saisie, inventaires, position de l'ancien hôte et progression d'un monde ouvert ne sont pas conservés. L'état est capturé à un instant donné, pas en continu. Ne pas déplacer les objets entre la capture et l'arrêt.

## Procédure sur deux PC
1. Compiler le même build 0.1.5-dev sur les deux machines. Générer VRTest et ses commandes selon DEVELOPMENT-WINDOWS.md et LAN-MENU.md. Partie LAN de confiance uniquement.
2. Le client ouvre le menu B et choisit VOLONTAIRE POUR REPRISE (mesures locales valides et absence de surcharge requises).
3. L'hôte sélectionne PREPARER TRANSFERT. Le serveur identifie l'unique client volontaire, relâche les objets saisis, capture la scène et transmet le point de reprise par RPC fiable. Si la scène est hors des limites du prototype, le transfert est refusé.
4. Le client valide le format et sauvegarde localement dans le slot NexusHandoffV1, puis confirme le résultat au serveur. Attendre la confirmation positive affichée à l'hôte. En cas d'échec ou de confirmation absente, conserver la partie. Un transfert non confirmé reste en attente ; annuler puis réactiver le volontariat permet de réessayer.
5. L'hôte sélectionne SOLO / QUITTER PARTIE et vérifie que son ancien serveur est arrêté, puis en informe le client. Le client revient en solo ou redémarre le jeu si nécessaire. Ne pas lancer la reprise tant que l'ancien serveur est actif.
6. Sur le PC du successeur, attendre les mesures locales, puis sélectionner REPRENDRE SAUVEGARDE. Cette action crée une nouvelle session LAN avec le point de reprise local. L'arène tente de recréer les trois objets et le joueur hôte retrouve sa position si la destination n'est pas bloquée.
7. L'ancien hôte recherche la nouvelle session LAN et la rejoint manuellement.

Le fichier local peut être réutilisé explicitement ; il ne constitue pas un jeton d'autorité exclusif. Le protocole ne garantit pas l'absence de deux hôtes concurrents : la coordination manuelle est obligatoire. Un client LAN non fiable peut mentir sur la sauvegarde. Pas de chiffrement ni de consensus, pas de reprise automatique après panne, pas de sauvegarde périodique, pas de reconnexion automatique.

## Validation à effectuer
Tester succès de sauvegarde et de restauration, absence de volontaire, annulation, refus pour surcharge, objet hors arène, destination bloquée, fichier absent/invalide, rupture avant confirmation et réutilisation d'un fichier ancien. Vérifier les trois objets après restauration (un échec de spawn est journalisé et nécessite une intervention). Vérifier que l'ancien serveur a effectivement cessé d'écouter. Mesurer la durée de coupure et les performances. Ne pas exposer ce prototype à Internet.

## Suite
Avant une migration automatique, développer un identifiant de session stable avec génération d'autorité, mécanisme de clôture confirmé, protection contre le split-brain, sauvegardes périodiques, transfert des identités et reconnexion. L'univers persistant et la distribution géographique des secteurs restent des travaux distincts.
