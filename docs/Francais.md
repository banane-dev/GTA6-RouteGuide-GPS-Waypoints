# RouteGuide · Flèches GPS et points de passage pour GTA VI

[**Télécharger la v1.0 (ZIP)**](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/download/v1.0/RouteGuide-1.0-VODKA.zip) · [ASI seule](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/download/v1.0/RouteGuide.asi) · [RouteGuide.ini](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/download/v1.0/RouteGuide.ini) · [Notes de version](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/tag/v1.0)

[English](../README.md) · [Deutsch](Deutsch.md) · [Réglages](#réglages)

**Placez un point de passage sur la carte comme d’habitude.** RouteGuide utilise les chevrons de course de GTA VI pour vous indiquer où tourner, directement au carrefour. Une colonne lumineuse translucide marque votre destination. Si vous vous garez dans la rue voisine, elle vous guide encore à pied. Le jeu calcule l’itinéraire. Aucune touche ni aucun menu supplémentaire ne sont nécessaires.

## Installation

Pour le **mode Histoire de GTA VI 1.0.2.1** sous Windows x64, build **1794606036**, avec **VODKA** et **ViceHook**. La version de référence de ViceHook est la 0.3.4. RouteGuide vérifie la version du jeu au démarrage. Mode solo uniquement.

1. Fermez le jeu et décompressez **RouteGuide-1.0-VODKA.zip**.
2. Copiez `RouteGuide.asi` et `RouteGuide.ini` dans le dossier `mods` de VODKA, à côté de `ViceHook.dll`. Activez les mods natifs et ViceHook dans votre profil.
3. Pour éviter les doublons avec **DriveHUD**, désactivez **Route in world**. Vous pouvez garder le compteur de vitesse et **Route in HUD**. Avec **x3GPS**, réglez `arrows=0` dans la section `[x3gps]` de `x3gps.ini`.
4. Lancez le mode Histoire. Pour un premier essai, placez un point de passage à quelques rues de vous, après un carrefour où il faut tourner.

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

Fermez le jeu et faites une copie de `mods\RouteGuide.ini`. Modifiez les valeurs après `=` dans la section `[RouteGuide]`, enregistrez le fichier et relancez le jeu. Les commentaires en anglais de [RouteGuide.ini](../src/RouteGuide.ini) expliquent les 13 réglages, leurs valeurs par défaut et les plages autorisées. Le tableau final propose deux exemples pour rendre les repères plus discrets ou plus visibles.

Avec `ArrowSizePercent=75` et `BeaconWidthPercent=60`, les flèches sont plus petites et la balise plus fine. `ShowSecondTurn=0` affiche uniquement le prochain virage. Pour choisir vos couleurs, réglez `UseMapColor=0` et indiquez six chiffres hexadécimaux sans `#` pour `WaypointColor` et `MissionColor`. Le jeu sélectionne la teinte disponible la plus proche.

## Dépannage

- Après avoir chargé une sauvegarde, recherchez `RouteGuide 1.0` et `native race chevron and cylinder available` dans `mods\ViceHook.log`. À pied, avec les réglages par défaut et un point personnel à au moins 30 m, vous devriez voir `foot, goal=created (1), native arrows=0`.
- Sans données routières utilisables, les flèches peuvent manquer. Si le GPS fournit peu de points, une courbe peut être signalée comme un virage. Les obstacles et le nombre de marqueurs disponibles limitent l’affichage. Des objets chargés tardivement peuvent masquer les flèches. Au loin, la balise peut apparaître devant le décor.
- **Désinstallation** – Fermez le jeu et retirez uniquement `RouteGuide.asi` et `RouteGuide.ini`. Rétablissez si nécessaire les réglages des autres mods de navigation.

## Crédits

[Sources et crédits](../README.md#credits-and-notices) · [Mentions de licence](../NOTICES.txt) · **banane-dev**
