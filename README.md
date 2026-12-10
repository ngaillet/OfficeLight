# ESP8266 SK6812 RGBW LED Strip Controller

Contrôleur de bande LED SK6812 RGBW (60 LEDs) pour NodeMCU ESP8266 (ESP-12E) avec interface web et MQTT.

## 🎬 Démo

### Vidéo de démonstration
![Demo](src/Demo.mov)

### Interface Web
![Interface Web](src/ScreenShot.png)

## 📋 Fonctionnalités

- **Démarrage immédiat** : Blanc sur canal W dès la mise sous tension (sans attendre WiFi/MQTT)
- **Interface Web** : Page HTML responsive embarquée (port 80) avec API REST JSON
- **MQTT** : Contrôle complet via topics MQTT avec état publié (retain) et Last Will
- **Animation arc-en-ciel** : Chenillard non-bloquant basé sur `millis()`
- **Reconnexion robuste** : WiFi et MQTT non-bloquants avec relance périodique

## 🔌 Câblage

| Composant | Broche NodeMCU | GPIO | Note |
|-----------|----------------|------|------|
| Bande LED DATA | D1 | GPIO5 | **Nécessite convertisseur 3.3V → 5V** |
| Bande LED GND | GND | - | Masse commune avec ESP |
| Bande LED 5V | 5V IN (ou ext.) | - | Alimentation externe recommandée |
| ESP8266 5V | 5V IN (VIN) | - | Alimentation ESP via broche 5V |

### ⚠️ Important : Convertisseur de niveau logique

Le GPIO5 (D1) de l'ESP8266 sort du **3.3V**. La bande SK6812 attend du **5V** sur sa ligne DATA.
**Un convertisseur de niveau (level shifter) 3.3V → 5V est indispensable** pour un fonctionnement fiable.
Sans lui, la bande peut clignoter, afficher de mauvaises couleurs, ou ne pas fonctionner du tout.

### Alimentation

- **60 LEDs SK6812 RGBW** : ~60 × 4 canaux × 20mA = **~4.8A max** (blanc plein à 100%)
- Prévoir une alimentation 5V **≥ 5A** pour la bande
- L'ESP8266 peut être alimenté via sa broche 5V IN (VIN) depuis la même source
- **Masse commune** obligatoire entre ESP et bande LED

## 📁 Structure du projet

```
.
├── platformio.ini          # Configuration PlatformIO
├── include/
│   ├── config.example.h    # Modèle de configuration (versionné)
│   └── config.h            # Configuration locale (gitignored)
├── src/
│   ├── main.cpp            # Point d'entrée, setup, loop
│   ├── led_control.h/.cpp  # Gestion LED, effets, état
│   ├── web_server.h/.cpp   # Serveur HTTP + page HTML
│   └── mqtt_control.h/.cpp # Client MQTT
├── .gitignore
└── README.md
```

## ⚙️ Configuration

1. Copier `include/config.example.h` vers `include/config.h`
2. Modifier `config.h` avec vos valeurs :
   - `WIFI_SSID` / `WIFI_PASSWORD`
   - `MQTT_BROKER_IP` / `MQTT_BROKER_PORT`
   - `MQTT_USERNAME` / `MQTT_PASSWORD` (optionnel)
   - `MQTT_TOPIC_PREFIX` (défaut: `maison/bande1/`)
   - `DEFAULT_BRIGHTNESS` (0-100, défaut: 50)
   - `DEFAULT_WHITE_VALUE` (0-255, défaut: 255)
   - `DEFAULT_MODE` (`static` ou `rainbow`)
   - `DEFAULT_RAINBOW_SPEED` (1-100, défaut: 20)

## 🏗️ Compilation

```bash
# Compiler
pio run

# Upload (quand le matériel est connecté)
pio run -t upload

# Monitor série
pio device monitor
```

## 🌐 Interface Web

Accéder à `http://<IP_ESP8266>/` dans un navigateur.

### Contrôles disponibles :
- **Interrupteur Marche/Arrêt**
- **Luminosité globale** (0-100%)
- **Canal Blanc W** (0-255)
- **Sélecteur couleur RGB** (mode statique)
- **Bouton "Blanc pur"** (W=255, RGB=0)
- **Mode** : Statique / Arc-en-ciel chenillard
- **Vitesse chenillard** (1-100)

### API REST

| Endpoint | Méthode | Description |
|----------|---------|-------------|
| `/api/state` | GET | État complet en JSON |
| `/api/set` | POST | Modifier l'état (JSON partiel) |

**Exemple GET /api/state :**
```json
{
  "power": true,
  "brightness": 50,
  "white": 255,
  "color": "#000000",
  "mode": "static",
  "speed": 20
}
```

**Exemple POST /api/set :**
```json
{
  "brightness": 75,
  "color": "#FF8800",
  "mode": "rainbow",
  "speed": 50
}
```

## 📡 MQTT

### Topics de commande (entrée)

| Topic | Payload | Description |
|-------|---------|-------------|
| `maison/bande1/set/power` | `ON` / `OFF` / `true` / `false` / `1` / `0` | Alimentation |
| `maison/bande1/set/brightness` | `0` à `100` | Luminosité globale |
| `maison/bande1/set/white` | `0` à `255` | Canal blanc W |
| `maison/bande1/set/color` | `#RRGGBB` ou `RRGGBB` | Couleur RGB |
| `maison/bande1/set/mode` | `static` / `rainbow` | Mode d'animation |
| `maison/bande1/set/speed` | `1` à `100` | Vitesse chenillard |

### Topics d'état (sortie, retain=true)

| Topic | Description |
|-------|-------------|
| `maison/bande1/state` | État complet JSON (identique à /api/state) |
| `maison/bande1/status` | `online` / `offline` (LWT) |

### Exemples mosquitto_pub

```bash
# Allumer
mosquitto_pub -t maison/bande1/set/power -m "ON"

# Éteindre
mosquitto_pub -t maison/bande1/set/power -m "OFF"

# Luminosité 75%
mosquitto_pub -t maison/bande1/set/brightness -m "75"

# Canal blanc à 128
mosquitto_pub -t maison/bande1/set/white -m "128"

# Couleur orange
mosquitto_pub -t maison/bande1/set/color -m "#FF8800"

# Mode arc-en-ciel
mosquitto_pub -t maison/bande1/set/mode -m "rainbow"

# Vitesse chenillard
mosquitto_pub -t maison/bande1/set/speed -m "50"

# Combinaison : blanc chaud doux
mosquitto_pub -t maison/bande1/set/color -m "#000000"
mosquitto_pub -t maison/bande1/set/white -m "200"
mosquitto_pub -t maison/bande1/set/brightness -m "40"
```

## 🧪 Procédure de test

### 1. Test au boot (sans réseau)
- Alimenter l'ESP8266
- **Résultat attendu** : Bande allumée en blanc pur (canal W seulement) à 50% luminosité

### 2. Test interface web
- Connecter l'ESP au WiFi
- Ouvrir `http://<IP>/` dans navigateur
- Vérifier : curseurs fonctionnels, bouton "Blanc", sélecteur couleur, bascule mode/vitesse
- Vérifier : état persiste après rechargement page

### 3. Test animation arc-en-ciel
- Sur page web : sélectionner "Arc-en-ciel chenillard"
- Vérifier : animation fluide, curseur vitesse fonctionnel
- Vérifier : interface web et MQTT restent réactifs pendant l'animation

### 4. Test MQTT (chaque topic)
```bash
# Depuis un terminal avec mosquitto_clients installé
mosquitto_sub -t 'maison/bande1/#' -v  # Surveiller tous les topics

# Dans un autre terminal, tester chaque commande :
mosquitto_pub -t maison/bande1/set/power -m "OFF"
mosquitto_pub -t maison/bande1/set/power -m "ON"
mosquitto_pub -t maison/bande1/set/brightness -m "30"
mosquitto_pub -t maison/bande1/set/white -m "100"
mosquitto_pub -t maison/bande1/set/color -m "#00FF00"
mosquitto_pub -t maison/bande1/set/mode -m "rainbow"
mosquitto_pub -t maison/bande1/set/speed -m "80"
mosquitto_pub -t maison/bande1/set/mode -m "static"
```
- Vérifier : chaque commande met à jour la bande ET republie l'état sur `maison/bande1/state`
- Vérifier : page web reflète les changements MQTT (polling 2s)

### 5. Test reconnexion
- Couper le broker MQTT → vérifier `status` passe à `offline` (LWT)
- Redémarrer le broker → vérifier reconnexion auto et `status` = `online`
- Couper le WiFi → vérifier que l'animation continue
- Rétablir le WiFi → vérifier reconnexion auto

## ✅ Points à valider sur le matériel réel

1. **Ordre des couleurs GRBW** : Le code utilise `NEO_GRBW` (Adafruit NeoPixel). Vérifier que le blanc pur s'affiche correctement (pas de teinte colorée).
2. **Niveau logique D1 (GPIO5)** : Mesurer la tension sur la ligne DATA. Doit être ~5V après le level shifter. Sans level shifter : 3.3V = fonctionnement aléatoire.
3. **Dimensionnement alimentation** : Mesurer la consommation réelle. 60 LEDs RGBW à blanc plein = ~4.8A. Prévoir marge (alim 5V/6A recommandée).
4. **Masse commune** : Vérifier continuité GND entre ESP et bande LED.
5. **Longueur câble DATA** : Garder le câble DATA le plus court possible (< 2m idéalement). Au-delà : ajouter résistance 330-470Ω en série + condensateur 100µF sur l'alim bande.
6. **Premier LED** : Si instabilité, ajouter résistance 330-470Ω sur ligne DATA au plus près de la première LED.

## 📚 Bibliothèques utilisées

- **Adafruit NeoPixel** (^1.12.0) : Pilotage bande LED
- **PubSubClient** (^2.8) : Client MQTT
- **ESP8266WiFi** / **ESP8266WebServer** : Incluses dans le framework Arduino ESP8266

## 📝 Licence

Projet open-source pour usage personnel/éducatif.

---

*Développé pour NodeMCU ESP8266 (ESP-12E) + SK6812 RGBW 60 LEDs*