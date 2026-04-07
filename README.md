<h1 align="center">Welcome ESP32 WiFi RC Car 👋</h1>
<p>
  <img alt="Version" src="https://img.shields.io/badge/version-1.0.0-blue.svg?cacheSeconds=2592000" />
  <a href="https://farjeoui-portfolio.vercel.app/projects/Rc_Car-Robotique" target="_blank">
    <img alt="Documentation" src="https://img.shields.io/badge/documentation-yes-brightgreen.svg" />
  </a>
</p>

> Code C++ basé sur le framework Arduino (style bare-metal) pour un véhicule RC basé sur un ESP32, Le système crée un point d'accès WiFi (hotspot) permettant à n'importe quel navigateur mobile de se connecter sans infrastructure externe. La commande s'effectue via un joystick tactile qui envoie les données de direction en temps réel via WebSocket. Le firmware gère simultanément le pilotage PWM des deux moteurs DC via un pont en H L298N, et l'affichage OLED de la direction courante avec des flèches dessinées pixel par pixel..​

## Installation & Déploiement

### Option 1 : Déploiement sur le matériel (ESP32 DevKit)
1. **Assemblage du circuit :** Réalisez le câblage entre l'ESP32, le pont en H L298N, les moteurs DC et l'écran OLED.
2. **Configuration de l'IDE :** Ouvrez le projet avec **Arduino IDE**.
3. **Sélection de la carte :** Allez dans `Outils` > `Type de carte` et sélectionnez votre modèle (ex: **DOIT ESP32 DEVKIT V1**).
4. **Sélection du port :** Allez dans `Outils` > `Port` et sélectionnez le port **COM** correspondant à votre ESP32.
5. **Téléversement :** Cliquez sur "Téléverser" (maintenez le bouton `BOOT` de l'ESP32 enfoncé lors de la connexion si nécessaire).

### Option 2 : Simulation logicielle
Si vous n'avez pas le matériel sous la main, vous pouvez simuler le projet :
* **Proteus :** Utilisez Proteus en intégrant une librairie ESP32 pour simuler les signaux PWM envoyés au L298N et l'affichage OLED.
* **Autres logiciels :** Le code peut également être testé sur des simulateurs en ligne compatibles avec l'écosystème Arduino/ESP32 (comme Wokwi).

## Comment tester

Une fois le code téléversé ou la simulation lancée :
1. Prenez votre smartphone et recherchez les réseaux WiFi disponibles.
2. Connectez-vous au point d'accès (Hotspot) généré par l'ESP32.
3. Ouvrez votre navigateur web mobile et entrez l'adresse IP locale de l'ESP32 (généralement `192.168.4.1`).
4. Le joystick tactile apparaîtra : vous pouvez maintenant piloter la voiture via WebSocket !

## Author

👤 **Adam Farjeoui**

* Website: https://farjeoui-portfolio.vercel.app
* Github: [@adam-dev-hub](https://github.com/adam-dev-hub)
* LinkedIn: [@Adam Al Farjeoui](www.linkedin.com/in/adam-al-farjeoui)

## Show your support

Give a ⭐️ if this project helped you!

***
_This README was generated with ❤️ by [readme-md-generator](https://github.com/kefranabg/readme-md-generator)_