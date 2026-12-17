# SMART BOILER

Système intelligent de gestion et de contrôle d’une chaudière à eau, basé sur le **PIC16F877A**, programmé en C avec **MikroC** et simulé sous **Proteus ISIS**.

**🎯 Notre objectif :** améliorer la sécurité, la fiabilité et la gestion énergétique de la chaudière grâce à l’automatisation.

## Fonctionnalités

- Mesure de la température (LM35) et du niveau d’eau (simulé par un potentiomètre)
- Remplissage automatique du réservoir sous 20 %, jusqu’à 80 %
- Chauffage avec consigne à 60 °C et reprise sous 55 °C
- Protection contre la surchauffe à partir de 90 °C
- Arrêt d’urgence par interruption externe
- Détection du débit par Timer0 en mode compteur
- Historique en EEPROM (cycles de chauffage, surchauffes, remplissages)
- Affichage sur LCD 16×2, LED et buzzer

## Brochage

| Broche | Composant |
|---|---|
| RA0 / AN0 | Capteur de température LM35 |
| RA1 / AN1 | Potentiomètre (niveau d’eau) |
| RA4 / T0CKI | Débitmètre |
| RB0 / INT | Bouton d’arrêt d’urgence |
| RB4 | Bouton START |
| RB5 | Bouton STOP |
| RB6 | Bouton RESET |
| RB7 | Bouton HISTORIQUE |
| RC0 | LED verte |
| RC1 | LED jaune |
| RC2 | Résistance chauffante |
| RC3 | Électrovanne |
| RC4 | LED rouge |
| RC5 | Buzzer |
| RD0, RD1 | LCD RS, EN |
| RD4 à RD7 | LCD D4 à D7 |

## Fonctionnement

| Situation | Réaction du système |
|---|---|
| Au repos | LED verte allumée, en attente de START |
| Niveau < 20 % | Chauffage coupé, électrovanne ouverte, LED jaune (jusqu’à 80 %) |
| Niveau suffisant et eau à chauffer | Résistance activée, LED rouge |
| T ≥ 60 °C | Chauffage coupé, LED verte |
| T ≥ 90 °C | Chauffage et électrovanne coupés, buzzer, LED rouge clignotante |
| Arrêt d’urgence | Blocage du système, buzzer, LED rouge clignotante |

**RESET** réinitialise le système après une anomalie (si T < 60 °C, niveau ≥ 80 % et bouton d’urgence relâché) et remet l’historique à zéro.

## Mémoire EEPROM

| Adresse | Donnée |
|---|---|
| 0x00 | Nombre de cycles de chauffage |
| 0x01 | Nombre de surchauffes |
| 0x02 | Nombre de remplissages |

Chaque compteur est limité à 254.

## Simulation

1. Ouvrir le code dans MikroC et sélectionner le PIC16F877A.
2. Compiler le projet pour générer le fichier `.hex`.
3. Ouvrir le schéma dans Proteus ISIS.
4. Charger le fichier `.hex` dans le microcontrôleur, avec la même fréquence d’horloge que dans MikroC.
5. Lancer la simulation, puis appuyer sur START.

## Limites et améliorations possibles

- Le projet est validé en simulation.
- Le niveau d’eau est simulé par un potentiomètre.
- Le débit est lu par scrutation. Pour un débit élevé, utiliser l’interruption de débordement de Timer0.

