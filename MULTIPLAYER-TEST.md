# NEXUS VR v0.1.2-dev — test réseau privé LAN

Statut : sources expérimentales, aucune compilation ni validation sur casque effectuée.

## Préparation

Compiler le même commit sous Unreal Engine 5.6 sur Windows, générer VRTest et les commandes selon DEVELOPMENT-WINDOWS.md, puis produire un package Development Win64. Utiliser le même build sur les deux PC, avec un runtime OpenXR actif sur chacun. Ne pas exposer le prototype sur Internet : connexion directe LAN de confiance uniquement, sans authentification ni chiffrement applicatif. Un pare-feu peut nécessiter une autorisation Windows limitée au réseau privé pour UDP 7777 ; ne pas désactiver le pare-feu.

## Lancement

Depuis PowerShell, avec le chemin réel du package :

```powershell
# Hôte
.\Scripts\Start-NexusVR.ps1 -Exe "C:\NexusBuild\NexusVR.exe" -Mode Host
# Client (remplacer l'adresse par celle de l'hôte sur le LAN)
.\Scripts\Start-NexusVR.ps1 -Exe "C:\NexusBuild\NexusVR.exe" -Mode Join -Address 192.168.1.20
# Solo
.\Scripts\Start-NexusVR.ps1 -Exe "C:\NexusBuild\NexusVR.exe" -Mode Solo
```

Alternative : lancer le binaire packagé avec `/Game/NexusVR/Maps/VRTest?listen -port=7777 -vr -log` pour l'hôte et `192.168.1.20:7777 -vr -log` pour le client. Aucune ouverture de port Internet ni service de découverte automatique n'est inclus.

## Critères de validation

- Deux joueurs rejoignent la même salle, sans création en double des objets.
- Repères de tête et de mains distants visibles et interpolés. Le rendu VR local ne dépend pas de la réplication.
- Déplacement par CharacterMovement, rotation et téléportation validées par l'hôte. Mesurer les corrections visuelles sur le client ; aucune prédiction spécifique des téléportations n'est incluse.
- Une main à la fois peut détenir un objet ; deux joueurs tentant la même saisie ne doivent pas obtenir deux contraintes physiques concurrentes.
- Relâchement lors d'une perte de suivi, d'une déconnexion ou après absence de poses valides pendant 0,5 s côté serveur.
- Mesurer stat unit, stat fps, stat net sur les deux machines ; relever ping, pertes, débit et charge de l'hôte. En cas de surcharge réduire les objectifs de rendu ou arrêter l'hébergement.

La fréquence d'envoi visée est 20 Hz pour les poses, avec interpolation distante. Ce n'est pas une mesure réelle de débit ni de fluidité. Pas de migration d'hôte, découverte Internet, authentification, voix, modèle de corps complet ou persistance. Le code de validation des poses et des interactions est une première barrière, pas un système anti-triche. Limites room-scale et collisions du prototype inchangées.
