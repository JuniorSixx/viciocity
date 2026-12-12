<p align="center">
  <img src="docs/logo.png" width="110" alt="Vicio City">
</p>

<h1 align="center">Vicio City</h1>

<p align="center">
  Trainer pour le mode histoire de <b>GTA VI</b>, créé de zéro au Brésil 🇧🇷
</p>

<p align="center">
  <a href="README.md">Português</a> ·
  <a href="README.en.md">English</a> ·
  <a href="README.es.md">Español</a> ·
  <b>Français</b> ·
  <a href="README.de.md">Deutsch</a> ·
  <a href="README.it.md">Italiano</a>
</p>

---

> [!IMPORTANT]
> **Testé uniquement sur le launcher VODKA** (v0.6.3) avec GTA VI **Scarlett 1.0.2.1**.
> Avec une autre version du jeu ou un autre launcher, il ne se connectera probablement pas.
> Conçu **uniquement pour le mode histoire (hors ligne)**. Ne l'utilisez pas en ligne.

## À propos

Vicio City est un panneau de triches pour le mode histoire. Il se compose de deux parties :

- **VicioCity.exe** : le panneau, au style sombre, avec catégories, raccourcis clavier et état du jeu en temps réel.
- **trainervi_v2.dll** : la partie qui tourne dans le jeu. Le panneau l'injecte automatiquement dès que le jeu démarre.

Aucun outil tiers n'est nécessaire : le panneau, la DLL et l'injecteur sont du code original.
L'interface du panneau est en portugais.

<p align="center">
  <img src="docs/screenshot.png" width="720" alt="Panneau Vicio City">
</p>

## Fonctions

### Joueur

| Fonction | Raccourci | Effet |
|---|---|---|
| Invincibilité | `Insert` | Balles, chutes, explosions et accidents ne font aucun dégât |
| Tout récupérer | `Home` | Remplit la santé et l'endurance, nettoie le sang et les vêtements mouillés |
| Courir plus vite | `Num 1` | Marche et course deux fois plus rapides |
| Super saut | `Num 2` | Une fois activé, appuyez sur `Espace` à pied pour sauter très haut, sans dégâts de chute |
| Endurance infinie | `Num 3` | Courir et nager sans fatigue, sans jamais se noyer |
| Toujours debout | — | Jamais renversé par les chocs, les balles ou les explosions |
| Invisible | `Num /` | Votre personnage disparaît de l'écran |
| Propulser en l'air | `Num 7` | Vous envoie (vous ou le véhicule) dans les airs |
| Aller au repère | `F6` | Téléporte au repère de la carte, avec 20 s sans dégâts |
| Avancer de 8 mètres | `Num *` | Courte téléportation vers l'avant, traverse les murs |

### Armes

| Fonction | Raccourci | Effet |
|---|---|---|
| Munitions infinies | `Num 8` | Aucune balle consommée, pas de rechargement |
| Remplir les munitions | `Num 9` | Munitions au maximum pour tous les types d'armes |

### Véhicule

| Fonction | Raccourci | Effet |
|---|---|---|
| Véhicule indestructible | `Num 4` | Pas de bosses, pas de crevaison, pas d'explosion |
| Réparer le véhicule | `Num 5` | Remet le véhicule à neuf instantanément |
| Moteur boosté | `Num 6` | Beaucoup plus de puissance et d'accélération |
| Propulsion | `Num +` | Pousse le véhicule vers l'avant à 250 km/h |
| Arrêt immédiat | `Num -` | Arrête le véhicule instantanément |
| Remettre sur roues | `Num .` | Remet le véhicule sur ses roues |
| Ceinture de sécurité | — | Jamais éjecté de la voiture ni de la moto |
| Véhicule sans gravité | — | Le véhicule flotte |

### Police

| Fonction | Raccourci | Effet |
|---|---|---|
| Augmenter la recherche | `Page Up` | Une étoile de plus |
| Baisser la recherche | `Page Down` | Une étoile de moins |
| Jamais recherché | `Delete` | La police ne vous poursuit jamais |

### Monde

| Fonction | Raccourci | Effet |
|---|---|---|
| Ralenti | `F8` | Tout le jeu tourne à 35 % de sa vitesse |
| Matin / Après-midi / Coucher de soleil / Nuit | — | Change l'heure de la journée |
| Soleil / Pluie / Brouillard | — | Change la météo |
| Météo normale | — | Rend le contrôle de la météo au jeu |

> Les raccourcis `Num` sont sur le pavé numérique, avec **Verr Num activé**.
> `F9` et `F10` ne sont pas utilisés car l'overlay de VODKA les utilise déjà.

## Utilisation

1. Lancez le jeu via **VODKA** et chargez le mode histoire.
2. Ouvrez **VicioCity.exe**. `trainervi_v2.dll` doit être dans le **même dossier**.
3. Quand le panneau affiche **Conectado** (connecté) avec votre santé, tout est actif.
4. Activez les fonctions depuis le panneau ou avec les raccourcis, même en plein écran.

Si vous ouvrez le panneau avant le jeu, il attend et se connecte tout seul au démarrage du jeu.

## Compilation

Prérequis :

- Windows 10 ou 11 (64 bits)
- [Zig](https://ziglang.org/download/) 0.17 ou plus récent (compile la DLL en C)
- .NET Framework 4 (inclus dans Windows ; compile le panneau en C#)

```powershell
git clone https://github.com/JuniorSixx/viciocity.git
cd viciocity
.\build.ps1 -Zig C:\chemin\vers\zig.exe
```

`VicioCity.exe` et `trainervi_v2.dll` se trouvent ensuite dans le dossier `bin`.

## Fonctionnement

- La DLL trouve les fonctions internes du jeu (natives) en lisant la table `.pdata` du module du jeu et résout **68 sur 68** natives utilisées.
- Elle s'accroche à la mise à jour des scripts du jeu : chaque fonction est appelée sur le bon thread, à chaque image.
- Le panneau communique avec la DLL par mémoire partagée (`Local\TrainerVI_shm`) : activations, commandes, santé et niveau de recherche.
- Chaque appel au jeu est protégé : si une fonction du jeu plante, elle est désactivée au lieu de faire planter le jeu.
- Une version plus récente de la DLL remplace l'ancienne pendant que le jeu tourne, sans redémarrage.
- Journal de diagnostic dans `%TEMP%\trainervi.log`.

## Limites

- Testé uniquement sur **VODKA v0.6.3** avec **GTA VI Scarlett 1.0.2.1**. Les mises à jour du jeu peuvent casser le hook ou les natives.
- Certaines fonctions du jeu figent cette version et ne sont donc **pas** incluses : gravité réduite et arrêt de l'horloge.
- À utiliser à vos risques et périls. Sauvegardez avant d'essayer de nouvelles choses.

## Avertissement

Projet de fan, sans but lucratif et sans lien avec Rockstar Games ni Take-Two Interactive.
GTA et Grand Theft Auto sont des marques de leurs propriétaires respectifs. Aucun fichier du jeu n'est distribué ici.

## Crédits

Créé par **[JuniorSixx](https://github.com/JuniorSixx)** 🇧🇷

Si ça vous plaît, laissez une ⭐ sur le dépôt.
