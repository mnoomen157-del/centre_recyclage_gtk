# Gestion d'un Centre de Recyclage Intelligent — Interface Graphique GTK+ 3

Application desktop développée en langage **C** avec la bibliothèque graphique **GTK+ 3**, dotée d'un thème personnalisé **Éco-Recyclage** (vert forêt, émeraude, menthe, teal, ambre et corail), assurant la traçabilité complète des déchets depuis leur réception jusqu'à leur tri, leur traitement et leur valorisation économique.

## Équipe du Projet

- **Mahmoud**
- **Wadie**
- **Taha**

## Architecture & Structures de Données Implémentées

1. **Tableau + Arbre Binaire de Recherche (`type_dechet.c`, `NoeudABR.c`)** : Catalogue des matériaux recyclables, jauges visuelles de remplissage (`GtkCellRendererProgress`), recherche rapide par identifiant en $O(\log n)$ avec compteur de comparaisons et affichage du parcours infixe.
2. **Liste Chaînée Simple (`apport.c`)** : Gestion dynamique des apports entrants, agents responsables et suivi coloré du cycle de vie (`Reçu`, `Trié`, `Valorisé`, `Rejeté`).
3. **File FIFO (`file.c`)** : Ordonnancement premier entré, premier sorti des lots triés en attente de passage en unité de valorisation.
4. **Pile LIFO (`pile.c`)** : Journal d'audit chronologique inversé et mécanisme d'annulation transactionnelle (`Undo`) de la dernière opération critique.
5. **Interface Graphique GTK+ 3 (`gui.c`, `gui_style.c`)** : Feuille de style CSS embarquée (`GtkCssProvider`), cartes KPI en temps réel, 5 onglets fonctionnels et barre de notification dynamique.

## Modules Complémentaires Conçus

- **Module 1 — Journal d'Audit & Annulation (`Pile LIFO`)** : Enregistre chaque action critique avec le nom de l'opérateur et permet d'annuler un tri, un rejet ou une valorisation erronée en restaurant l'intégrité des files et stocks.
- **Module 2 — Prévention de Saturation & Valorisation (`Tableau + ABR`)** : Surveille le seuil critique de remplissage ($\ge 80\%$) des bacs de stockage, déclenche les alertes visuelles et calcule les revenus générés (en DT) lors de l'expédition des bacs pleins.

## Installation des Dépendances GTK+ 3 & Compilation

### Sous Ubuntu / Debian / WSL
```bash
sudo apt update
sudo apt install build-essential libgtk-3-dev pkg-config
make
./centre_recyclage_gtk
```

### Sous Windows (MSYS2 MinGW64)
```bash
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-gtk3 mingw-w64-x86_64-pkgconf make
make
./centre_recyclage_gtk.exe
```

### Sous macOS (Homebrew)
```bash
brew install gtk+3 pkg-config
make
./centre_recyclage_gtk
```
