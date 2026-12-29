# RouteGuide · Flèches GPS et points de passage pour GTA VI

[**Télécharger la v1.0.1 (ZIP)**](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/download/v1.0.1/RouteGuide-1.0.1-VODKA.zip) · [ASI seule](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/download/v1.0.1/RouteGuide.asi) · [RouteGuide.ini](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/download/v1.0.1/RouteGuide.ini) · [Notes de version](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/tag/v1.0.1)

[English](../README.md) · [Deutsch](Deutsch.md) · [Réglages](#réglages)

**Placez un point de passage sur la carte comme d’habitude.** RouteGuide utilise les chevrons de course de GTA VI pour vous indiquer où tourner, directement au carrefour. Une colonne lumineuse translucide marque votre destination. Si vous vous garez dans la rue voisine, elle vous guide encore à pied. Le jeu calcule l’itinéraire. Aucune touche ni aucun menu supplémentaire ne sont nécessaires.

## Installation

**GTA VI en mode Histoire 1.0.2.1** sous Windows x64 (build 1794606036). Mode solo uniquement. Utilisez une seule version de ViceHook.

1. Fermez le jeu et décompressez le ZIP.
2. Copiez `RouteGuide.asi` et `RouteGuide.ini` dans **un seul** dossier.
   - **VISE avec son interface ViceHook** — utilisez `plugins` à côté de l’exécutable, y compris sur VODKA Continued avec VISE. Sur LarpMoreBetter, il s’agit généralement de `bin\plugins`.
   - **ViceHook autonome** sur VODKA, larp ou un autre environnement compatible — activez les mods natifs et utilisez le dossier `mods` actif contenant `ViceHook.dll`.
3. Conservez votre fichier INI lors des mises à jour. Relancez le jeu en mode Histoire. Placez un point de passage après un virage. En cas de flèches en double, désactivez « Route in world » dans DriveHUD ou choisissez `arrows=0` dans x3gps.ini.

**Erreur 1114 ou 126 ?** Vérifiez que le chargeur fournit ViceHook et qu’il existe une seule copie de ce fichier ASI. Après redémarrage, consultez `Vise.log` pour VISE ou `ViceHook.log` pour ViceHook autonome.

Pour garder vos réglages lors d’une mise à jour, remplacez seulement le fichier ASI. Il est identique dans les deux téléchargements. En l’absence du fichier INI, RouteGuide utilise ses réglages par défaut sans créer de fichier.

## Sur le trajet

| Situation | Indications |
| --- | --- |
| Au volant d’une voiture, à moto, à vélo ou en quad | Balise et, sur un itinéraire routier visible, jusqu’à deux changements de direction à venir |
| À pied | Balise, même sans itinéraire routier pour un point personnel |
| Aux commandes d’un bateau, d’un jet-ski, d’un avion, d’un hélicoptère, d’un train ou d’un autre véhicule | Balise dès que le jeu vous reconnaît comme conducteur ou pilote |
| En tant que passager | Aucune indication de RouteGuide |

Les flèches du second virage sont plus discrètes que celles du premier. La portée passe de 180 à 700 m selon votre vitesse. Pour un demi-tour, les chevrons forment un arc qui monte puis redescend vers la voie de retour. Chaque flèche s’estompe entre 20 et 5 m.

**À l’arrivée**, la balise s’affine puis disparaît. Avec `ShowDestination=1` et `ClearWaypointOnArrival=1`, RouteGuide retire votre point de passage personnel à 7 m ou moins sur le plan horizontal, avec un écart de hauteur maximal de 3 m. Il faut que l’altitude soit connue et que le point n’ait pas changé. En avion ou en hélicoptère, vous devez d’abord atterrir.

**En mission**, le guidage peut apparaître pour un lieu fixe avec un itinéraire GPS visible. Les cibles liées à une personne ou à un véhicule, les itinéraires masqués et les courses sont exclus. Le jeu gère les objectifs et leur validation.

## Réglages

Fermez le jeu et faites une copie de `RouteGuide.ini`. Modifiez les valeurs après `=` dans la section `[RouteGuide]`, enregistrez le fichier et relancez le jeu. Les commentaires en anglais de [RouteGuide.ini](../src/RouteGuide.ini) expliquent les 13 réglages, leurs valeurs par défaut et les plages autorisées. Le tableau final propose deux exemples pour rendre les repères plus discrets ou plus visibles.

Avec `ArrowSizePercent=75` et `BeaconWidthPercent=60`, les flèches sont plus petites et la balise plus fine. `ShowSecondTurn=0` affiche uniquement le prochain virage. Pour choisir vos couleurs, réglez `UseMapColor=0` et indiquez six chiffres hexadécimaux sans `#` pour `WaypointColor` et `MissionColor`. Le jeu sélectionne la teinte disponible la plus proche.

## Dépannage

- Après avoir chargé une sauvegarde, recherchez `RouteGuide 1.0.1` et `native race chevron and cylinder available` dans `Vise.log` ou `ViceHook.log`. À pied, avec les réglages par défaut et un point personnel à au moins 30 m, vous devriez voir `foot, goal=created (1), native arrows=0`.
- Sans données routières utilisables, les flèches peuvent manquer. Si le GPS fournit peu de points, une courbe peut être signalée comme un virage. Les obstacles et le nombre de marqueurs disponibles limitent l’affichage. Des objets chargés tardivement peuvent masquer les flèches. Au loin, la balise peut apparaître devant le décor.
- **Désinstallation** – Fermez le jeu et retirez uniquement `RouteGuide.asi` et `RouteGuide.ini`. Rétablissez si nécessaire les réglages des autres mods de navigation.

## Crédits

[Sources et crédits](../README.md#credits-and-notices) · [Mentions de licence](../NOTICES.txt) · **banane-dev**
