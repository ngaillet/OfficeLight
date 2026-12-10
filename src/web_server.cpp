/**
 * @file web_server.cpp
 * @brief Embedded HTTP web server implementation
 */

#include "web_server.h"

WebServerControl::WebServerControl(LedControl& led) : ledControl(led) {}

WebServerControl::~WebServerControl() {
    if (server) {
        server->stop();
        delete server;
        server = nullptr;
    }
}

void WebServerControl::begin() {
    server = new ESP8266WebServer(WEB_SERVER_PORT);
    
    // Routes
    server->on("/", HTTP_GET, [this]() { handleRoot(); });
    server->on("/api/state", HTTP_GET, [this]() { handleApiState(); });
    server->on("/api/set", HTTP_POST, [this]() { handleApiSet(); });
    server->onNotFound([this]() { handleNotFound(); });
    
    // CORS headers for all responses
    server->on("/", HTTP_OPTIONS, [this]() {
        server->sendHeader("Access-Control-Allow-Origin", "*");
        server->sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        server->sendHeader("Access-Control-Allow-Headers", "Content-Type");
        server->send(204);
    });
    server->on("/api/state", HTTP_OPTIONS, [this]() {
        server->sendHeader("Access-Control-Allow-Origin", "*");
        server->sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        server->sendHeader("Access-Control-Allow-Headers", "Content-Type");
        server->send(204);
    });
    server->on("/api/set", HTTP_OPTIONS, [this]() {
        server->sendHeader("Access-Control-Allow-Origin", "*");
        server->sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        server->sendHeader("Access-Control-Allow-Headers", "Content-Type");
        server->send(204);
    });
    
    server->begin();
    Serial.println(F("Web server started on port 80"));
}

void WebServerControl::handleClient() {
    if (server) {
        server->handleClient();
    }
}

void WebServerControl::handleRoot() {
    if (server) {
        server->sendHeader("Access-Control-Allow-Origin", "*");
        server->send(200, "text/html", getHtmlPage());
    }
}

void WebServerControl::handleApiState() {
    if (server) {
        server->sendHeader("Access-Control-Allow-Origin", "*");
        server->sendHeader("Cache-Control", "no-cache");
        server->send(200, "application/json", ledControl.stateToJson());
    }
}

void WebServerControl::handleApiSet() {
    if (!server) return;
    
    server->sendHeader("Access-Control-Allow-Origin", "*");
    
    if (!server->hasArg("plain")) {
        server->send(400, "application/json", "{\"error\":\"No JSON body\"}");
        return;
    }
    
    String json = server->arg("plain");
    json.trim();
    
    if (json.length() == 0) {
        server->send(400, "application/json", "{\"error\":\"Empty JSON body\"}");
        return;
    }
    
    bool changed = ledControl.applyJson(json);
    
    if (changed) {
        server->send(200, "application/json", ledControl.stateToJson());
    } else {
        server->send(400, "application/json", "{\"error\":\"Invalid or unchanged values\"}");
    }
}

void WebServerControl::handleNotFound() {
    if (server) {
        server->sendHeader("Access-Control-Allow-Origin", "*");
        server->send(404, "application/json", "{\"error\":\"Not found\"}");
    }
}

const char* WebServerControl::getHtmlPage() {
    return R"HTML(
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Bande LED SK6812 RGBW</title>
    <style>
        * { box-sizing: border-box; margin: 0; padding: 0; }
        body { font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif; background: #1a1a2e; color: #eee; min-height: 100vh; padding: 20px; }
        .container { max-width: 480px; margin: 0 auto; }
        h1 { text-align: center; margin-bottom: 24px; font-size: 1.8rem; color: #fff; }
        .card { background: #16213e; border-radius: 12px; padding: 20px; margin-bottom: 16px; box-shadow: 0 4px 12px rgba(0,0,0,0.3); }
        .card h2 { font-size: 1.1rem; margin-bottom: 16px; color: #00d9ff; border-bottom: 1px solid #0f3460; padding-bottom: 8px; }
        .control-group { margin-bottom: 16px; }
        .control-group:last-child { margin-bottom: 0; }
        label { display: block; margin-bottom: 8px; font-size: 0.9rem; color: #aaa; }
        input[type="range"] { width: 100%; height: 8px; -webkit-appearance: none; background: #0f3460; border-radius: 4px; outline: none; }
        input[type="range"]::-webkit-slider-thumb { -webkit-appearance: none; width: 20px; height: 20px; background: #00d9ff; border-radius: 50%; cursor: pointer; transition: transform 0.1s; }
        input[type="range"]::-webkit-slider-thumb:hover { transform: scale(1.1); }
        input[type="range"]::-moz-range-thumb { width: 20px; height: 20px; background: #00d9ff; border: none; border-radius: 50%; cursor: pointer; }
        .value-display { display: inline-block; min-width: 40px; text-align: right; font-family: monospace; color: #00d9ff; }
        .color-picker-wrapper { display: flex; gap: 12px; align-items: center; flex-wrap: wrap; }
        input[type="color"] { width: 60px; height: 60px; border: none; border-radius: 8px; cursor: pointer; background: none; }
        input[type="color"]::-webkit-color-swatch-wrapper { padding: 0; }
        input[type="color"]::-webkit-color-swatch { border-radius: 8px; border: 2px solid #0f3460; }
        .btn { padding: 12px 24px; border: none; border-radius: 8px; font-size: 1rem; font-weight: 600; cursor: pointer; transition: all 0.2s; }
        .btn-primary { background: #00d9ff; color: #1a1a2e; }
        .btn-primary:hover { background: #00b8d4; transform: translateY(-1px); }
        .btn-secondary { background: #0f3460; color: #eee; }
        .btn-secondary:hover { background: #1a4a7a; }
        .btn-danger { background: #e94560; color: #fff; }
        .btn-danger:hover { background: #d63050; }
        .btn:disabled { opacity: 0.5; cursor: not-allowed; transform: none; }
        .btn-group { display: flex; gap: 12px; flex-wrap: wrap; }
        .btn-group .btn { flex: 1; min-width: 120px; }
        .toggle { display: flex; align-items: center; gap: 12px; }
        .toggle input[type="checkbox"] { width: 50px; height: 26px; -webkit-appearance: none; background: #0f3460; border-radius: 13px; position: relative; cursor: pointer; outline: none; }
        .toggle input[type="checkbox"]::before { content: ''; position: absolute; top: 2px; left: 2px; width: 22px; height: 22px; background: #fff; border-radius: 50%; transition: left 0.2s; }
        .toggle input[type="checkbox"]:checked { background: #00d9ff; }
        .toggle input[type="checkbox"]:checked::before { left: 26px; }
        .toggle label { margin: 0; font-size: 1rem; cursor: pointer; }
        .status { text-align: center; padding: 12px; border-radius: 8px; font-size: 0.9rem; margin-top: 16px; }
        .status.connected { background: #0f3460; color: #00d9ff; }
        .status.disconnected { background: #3d0f1a; color: #e94560; }
        .hidden { display: none !important; }
        @media (max-width: 400px) { .btn-group .btn { min-width: 100%; } }
    </style>
</head>
<body>
    <div class="container">
        <h1>🎨 Bande LED SK6812 RGBW</h1>
        
        <div class="card">
            <h2>💡 Alimentation</h2>
            <div class="toggle">
                <input type="checkbox" id="powerToggle" checked>
                <label for="powerToggle">Marche / Arrêt</label>
            </div>
        </div>
        
        <div class="card">
            <h2>☀️ Luminosité globale</h2>
            <div class="control-group">
                <input type="range" id="brightness" min="0" max="100" value="50">
                <span><span class="value-display" id="brightnessVal">50</span>%</span>
            </div>
        </div>
        
        <div class="card">
            <h2>⚪ Canal Blanc (W)</h2>
            <div class="control-group">
                <input type="range" id="white" min="0" max="255" value="255">
                <span><span class="value-display" id="whiteVal">255</span>/255</span>
            </div>
        </div>
        
        <div class="card">
            <h2>🌈 Couleur RGB (Mode Statique)</h2>
            <div class="color-picker-wrapper">
                <input type="color" id="colorPicker" value="#000000">
                <span id="colorHex">#000000</span>
            </div>
            <div class="btn-group" style="margin-top: 12px;">
                <button class="btn btn-primary" id="btnWhite">Blanc pur (W seul)</button>
            </div>
        </div>
        
        <div class="card">
            <h2>⚙️ Mode d'animation</h2>
            <div class="control-group">
                <select id="modeSelect" style="width: 100%; padding: 12px; background: #0f3460; border: none; border-radius: 8px; color: #eee; font-size: 1rem;">
                    <option value="static">Statique</option>
                    <option value="rainbow">Arc-en-ciel chenillard</option>
                </select>
            </div>
            <div class="control-group" id="speedGroup">
                <label>Vitesse du chenillard <span class="value-display" id="speedVal">20</span>/100</label>
                <input type="range" id="speed" min="1" max="100" value="20">
            </div>
        </div>
        
        <div class="status disconnected" id="status">Déconnecté</div>
    </div>

    <script>
        // State management
        let currentState = {};
        let pollInterval = null;
        let isPolling = false;
        
        // DOM elements
        const elements = {
            powerToggle: document.getElementById('powerToggle'),
            brightness: document.getElementById('brightness'),
            brightnessVal: document.getElementById('brightnessVal'),
            white: document.getElementById('white'),
            whiteVal: document.getElementById('whiteVal'),
            colorPicker: document.getElementById('colorPicker'),
            colorHex: document.getElementById('colorHex'),
            btnWhite: document.getElementById('btnWhite'),
            modeSelect: document.getElementById('modeSelect'),
            speed: document.getElementById('speed'),
            speedVal: document.getElementById('speedVal'),
            speedGroup: document.getElementById('speedGroup'),
            status: document.getElementById('status')
        };
        
        // Initialize
        document.addEventListener('DOMContentLoaded', () => {
            fetchState();
            startPolling();
            setupEventListeners();
        });
        
        function setupEventListeners() {
            // Power toggle
            elements.powerToggle.addEventListener('change', () => {
                sendCommand({ power: elements.powerToggle.checked });
            });
            
            // Brightness slider
            elements.brightness.addEventListener('input', (e) => {
                elements.brightnessVal.textContent = e.target.value;
            });
            elements.brightness.addEventListener('change', (e) => {
                sendCommand({ brightness: parseInt(e.target.value) });
            });
            
            // White channel slider
            elements.white.addEventListener('input', (e) => {
                elements.whiteVal.textContent = e.target.value;
            });
            elements.white.addEventListener('change', (e) => {
                sendCommand({ white: parseInt(e.target.value) });
            });
            
            // Color picker
            elements.colorPicker.addEventListener('input', (e) => {
                elements.colorHex.textContent = e.target.value.toUpperCase();
            });
            elements.colorPicker.addEventListener('change', (e) => {
                sendCommand({ color: e.target.value.toUpperCase() });
            });
            
            // White button
            elements.btnWhite.addEventListener('click', () => {
                sendCommand({ color: '#000000', white: 255 });
                elements.colorPicker.value = '#000000';
                elements.colorHex.textContent = '#000000';
                elements.white.value = 255;
                elements.whiteVal.textContent = '255';
            });
            
            // Mode select
            elements.modeSelect.addEventListener('change', (e) => {
                sendCommand({ mode: e.target.value });
                toggleSpeedGroup(e.target.value === 'rainbow');
            });
            
            // Speed slider
            elements.speed.addEventListener('input', (e) => {
                elements.speedVal.textContent = e.target.value;
            });
            elements.speed.addEventListener('change', (e) => {
                sendCommand({ speed: parseInt(e.target.value) });
            });
        }
        
        function toggleSpeedGroup(show) {
            elements.speedGroup.style.display = show ? 'block' : 'none';
        }
        
        function updateUI(state) {
            currentState = state;
            
            // Power
            elements.powerToggle.checked = state.power;
            
            // Brightness
            elements.brightness.value = state.brightness;
            elements.brightnessVal.textContent = state.brightness;
            
            // White
            elements.white.value = state.white;
            elements.whiteVal.textContent = state.white;
            
            // Color
            elements.colorPicker.value = state.color;
            elements.colorHex.textContent = state.color.toUpperCase();
            
            // Mode
            elements.modeSelect.value = state.mode;
            toggleSpeedGroup(state.mode === 'rainbow');
            
            // Speed
            elements.speed.value = state.speed;
            elements.speedVal.textContent = state.speed;
            
            // Status
            elements.status.textContent = 'Connecté';
            elements.status.className = 'status connected';
        }
        
        async function fetchState() {
            try {
                const response = await fetch('/api/state');
                if (response.ok) {
                    const state = await response.json();
                    updateUI(state);
                    elements.status.textContent = 'Connecté';
                    elements.status.className = 'status connected';
                } else {
                    throw new Error('HTTP ' + response.status);
                }
            } catch (error) {
                console.error('Fetch state error:', error);
                elements.status.textContent = 'Déconnecté - ' + error.message;
                elements.status.className = 'status disconnected';
            }
        }
        
        async function sendCommand(payload) {
            try {
                const response = await fetch('/api/set', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' },
                    body: JSON.stringify(payload)
                });
                
                if (response.ok) {
                    const state = await response.json();
                    updateUI(state);
                } else {
                    const error = await response.json();
                    console.error('Command error:', error);
                    // Refresh state to sync
                    fetchState();
                }
            } catch (error) {
                console.error('Send command error:', error);
                elements.status.textContent = 'Erreur - ' + error.message;
                elements.status.className = 'status disconnected';
            }
        }
        
        function startPolling() {
            if (isPolling) return;
            isPolling = true;
            pollInterval = setInterval(fetchState, 2000);
        }
        
        function stopPolling() {
            if (pollInterval) {
                clearInterval(pollInterval);
                pollInterval = null;
            }
            isPolling = false;
        }
        
        // Handle page visibility
        document.addEventListener('visibilitychange', () => {
            if (document.hidden) {
                stopPolling();
            } else {
                startPolling();
                fetchState();
            }
        });
    </script>
</body>
</html>
)HTML";
}