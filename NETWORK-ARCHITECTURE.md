# NEXUS Distributed Network (NDN) — architecture proposée

Statut : sources v0.1.5-dev publiées ; aucune compilation ni validation multijoueur. Les jalons ultérieurs restent à l’état de conception. Voir [guide de test LAN](MULTIPLAYER-TEST.md).

## Principe

Chaque joueur peut volontairement héberger une partie tout en jouant (listen server Unreal Engine). Un seul serveur fait autorité sur la session : il valide les interactions, les déplacements et les objets physiques. Les clients contrôlent leur rendu VR local. Le mode solo reste disponible.

## Évolution envisagée

| Jalon | Objectif |
|---|---|
| v0.1.2 | Partie LAN à deux joueurs, réplication de la tête et des mains — sources publiées, non testées |
| v0.1.3 | Menu VR et découverte des parties LAN — sources publiées ; connexion Internet, relais et traversée NAT à étudier |
| v0.1.4 | Classement des parties LAN existantes selon ping, temps entre ticks et RAM ; protection d’admission. Sources publiées, 17 assertions C++ réussies ; intégration Unreal non validée. Débit, gigue, pertes et CPU/GPU séparés à mesurer. |
| v0.1.5 | Point de reprise transmis au client volontaire, sauvegarde locale et restauration manuelle — sources publiées, non testées. Élection, migration automatique et protection split-brain à développer. |
| v0.2 | Réplication par proximité, interpolation des avatars et budgets réseau |
| v0.3 | Recherche sur la distribution du monde entre hôtes de secteurs |

Les jalons sont des objectifs, pas des garanties de disponibilité ou de capacité.

## Fluidité et sécurité

- Le rendu de la tête et des mains du joueur local doit rester indépendant du réseau.
- Répliquer les poses distantes à une fréquence mesurée et interpoler leur affichage ; ne pas répliquer chaque image VR.
- Le serveur valide la possession des objets et résout les conflits de saisie.
- Mesurer ping, gigue, pertes, temps CPU/GPU et débit montant. Un hôte surchargé peut dégrader la fluidité.
- Hébergement volontaire et privé par défaut, contrôle des accès et validation serveur. Un hôte joueur reste une machine non fiable pour un univers compétitif.
- La migration nécessite une sauvegarde cohérente, un mécanisme empêchant deux hôtes concurrents et une reconnexion ; la perte brutale de l'hôte peut entraîner une perte de progression.
- Les communications vocales, la persistance du monde, les invitations et les serveurs dédiés restent des extensions.

## Monde distribué (recherche)

Un hôte faisant autorité par secteur ; plusieurs secteurs peuvent être gérés par différents ordinateurs. Il faut définir un registre de secteurs, l'identité des entités, un transfert d'autorité exclusif et la restauration en cas de panne. Les interactions à la frontière et la cohérence des sauvegardes sont à étudier. World Partition n'est pas un système de distribution de serveurs. Cette architecture est expérimentale et ne doit pas être confondue avec le listen server natif.

## Validation initiale

Deux PC Windows et deux casques compatibles OpenXR, un joueur hôte et un client. Tester connexion, poses, saisie concurrente, déconnexion et mesures de performances. Cible locale 72 Hz sur matériel compatible, sans promesse avant mesure.

Voir [politique de sélection d'hôte](HOST-SELECTION.md) pour les seuils, la formule, les limites et les tests.

Voir [reprise volontaire d’hôte](HOST-MIGRATION.md) pour le protocole et les limites.
