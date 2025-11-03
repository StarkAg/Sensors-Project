/*
  ESP8266 AP + DHT11 + MQ sensor live UI
  - ESP runs as AP: SSID "ESP_Sensor_Station", password "stark954"
  - DHT11 on D4 (change if needed)
  - MQ analog to A0
  - Serves page at http://192.168.4.1/
  - JSON endpoint at /sensor
*/

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include "DHT.h"

#define DHTPIN D4        // D4 on NodeMCU (GPIO2). Change if needed.
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);
ESP8266WebServer server(80);

const char* ssid = "ESP_Sensor_Station";
const char* password = "stark954";

unsigned long lastRead = 0;
const unsigned long readInterval = 1000; // ms - DHT11 minimum safe interval

float lastTemp = NAN;
float lastHum = NAN;
int lastMQ = 0;

// ----- HTML page (embedded) -----
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!doctype html>
<html>
<head>
  <meta charset="utf-8"/>
  <meta name="viewport" content="width=device-width,initial-scale=1"/>
  <title>ESP Sensor Dashboard</title>
  <style>
    body{font-family:system-ui, -apple-system, 'Segoe UI', Roboto, Arial; background:#000000; color:#ffffff;
         display:flex;align-items:center;justify-content:center;min-height:100vh;margin:0;padding:20px;}
    .card{width:100%;max-width:680px;background:#1a1a1a;border:1px solid #333333;border-radius:8px;padding:22px;
          box-shadow:none;}
    h1{margin:0 0 14px 0;font-size:20px;letter-spacing:0.6px;color:#ffffff;font-weight:700;}
    .grid{display:grid;grid-template-columns:1fr 1fr;gap:14px;}
    .tile{background:#1a1a1a;border:1px solid #333333;padding:16px;border-radius:8px; text-align:center; cursor:default;}
    .value{font-size:34px;font-weight:700;margin-top:6px;color:#ffffff;}
    .label{font-size:12px;color:#cccccc;margin-top:6px;text-transform:uppercase;letter-spacing:0.5px;}
    .bar{height:10px;background:#333333;border-radius:10px;margin-top:12px;overflow:hidden;}
    .bar > i{display:block;height:100%;width:0%;background:#ffffff;border-radius:8px;}
    .footer{margin-top:14px;font-size:12px;color:#cccccc;display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:10px;}
    button{background:#ffffff;border:0;padding:10px 14px;border-radius:8px;color:#000000;font-weight:600;cursor:pointer;
           box-shadow:none;text-transform:uppercase;letter-spacing:0.5px;font-size:12px;min-height:44px;}
    button:hover{background:#f0f0f0;transform:none;}
    button:active{background:#e0e0e0;}
    .status{font-size:13px;color:#ffffff;}
    .tile:hover{transform:none;border-color:#555555;}
    .tile.alert{border-color:#ff4444;animation:alertFlash 1s infinite;}
    @keyframes alertFlash{0%,100%{border-color:#ff4444;}50%{border-color:#ff8888;}}
    .screen-flash{position:fixed;top:0;left:0;width:100%;height:100%;background:rgba(255,68,68,0.1);pointer-events:none;z-index:10000;opacity:0;animation:premiumFlash 0.8s ease-out;}
    @keyframes premiumFlash{0%{opacity:0;}20%{opacity:0.4;}40%{opacity:0.2;}60%{opacity:0.3;}80%{opacity:0.1;}100%{opacity:0;}}
    #mqTile{grid-column:span 2;}
    .alert-panel{background:#1a1a1a;border:1px solid #333333;border-radius:8px;padding:16px;margin-top:14px;display:none;}
    .alert-panel.show{display:block;}
    .alert-row{display:flex;justify-content:space-between;align-items:center;margin-bottom:12px;gap:10px;}
    .alert-row:last-child{margin-bottom:0;}
    .alert-label{font-size:12px;color:#cccccc;flex:1;}
    .alert-input{background:#000000;border:1px solid #333333;color:#ffffff;padding:8px 12px;border-radius:6px;width:100px;font-size:12px;}
    .alert-input:focus{outline:none;border-color:#555555;}
    .toggle-switch{position:relative;width:44px;height:24px;background:#333333;border-radius:12px;cursor:pointer;transition:background 0.3s;}
    .toggle-switch.active{background:#ffffff;}
    .toggle-switch::after{content:'';position:absolute;width:20px;height:20px;background:#ffffff;border-radius:50%;top:2px;left:2px;transition:left 0.3s;}
    .toggle-switch.active::after{left:22px;background:#000000;}
    .alert-header{display:flex;justify-content:space-between;align-items:center;margin-bottom:12px;}
    .alert-title{font-size:14px;font-weight:600;color:#ffffff;}
    
    @media (max-width:1024px) {
      .card{padding:20px;}
      h1{font-size:18px;}
      .value{font-size:32px;}
    }
    
    @media (max-width:768px) {
      body{padding:15px;}
      .card{padding:18px;}
      .grid{gap:12px;}
      .tile{padding:14px;}
      .value{font-size:30px;}
      h1{font-size:16px;}
      .footer{flex-direction:column;align-items:stretch;text-align:center;}
      .footer > div:first-child{margin-bottom:8px;}
      button{width:100%;}
      .alert-panel{padding:14px;}
      .alert-row{flex-direction:column;align-items:stretch;gap:8px;}
      .alert-input{width:100%;}
    }
    
    @media (max-width:480px) {
      body{padding:10px;}
      .card{padding:16px;}
      h1{font-size:14px;margin-bottom:12px;}
      .grid{grid-template-columns:1fr;gap:10px;}
      .tile{padding:12px;}
      .value{font-size:28px;}
      .label{font-size:11px;}
      .bar{height:8px;margin-top:10px;}
      .footer{margin-top:12px;font-size:11px;}
      button{padding:12px 16px;font-size:11px;min-height:48px;}
      .status{font-size:11px;}
      #mqTile{grid-column:span 1;}
      .alert-panel{padding:12px;}
      .alert-title{font-size:12px;}
      .alert-label{font-size:11px;}
      .alert-input{font-size:11px;padding:6px 10px;}
    }
    
    @media (max-width:360px) {
      .value{font-size:24px;}
      h1{font-size:12px;}
      .card{padding:12px;}
    }
  </style>
</head>
<body>
  <div class="card">
    <h1>ESP SENSOR DASHBOARD</h1>
    <div class="grid">
      <div class="tile" id="tempTile" title="Temperature (°C)">
        <div class="label">Temperature</div>
        <div class="value" id="tempVal">-- °C</div>
        <div class="bar"><i id="tempBar"></i></div>
      </div>
      <div class="tile" id="humTile" title="Humidity (%)">
        <div class="label">Humidity</div>
        <div class="value" id="humVal">-- %</div>
        <div class="bar"><i id="humBar"></i></div>
      </div>
      <div class="tile" id="mqTile" title="MQ Sensor (raw ADC)">
        <div class="label">Gas level (MQ analog)</div>
        <div class="value" id="mqVal">--</div>
        <div class="bar"><i id="mqBar"></i></div>
      </div>
    </div>

    <div class="footer">
      <div class="status">AP SSID: <strong>ESP_Sensor_Station</strong>  •  Connect and open <code>http://192.168.4.1</code></div>
      <div style="display:flex;gap:10px;">
        <button id="alertBtn">ALERTS</button>
        <button id="refreshBtn">REFRESH</button>
      </div>
    </div>
    
    <div class="alert-panel" id="alertPanel">
      <div class="alert-header">
        <div class="alert-title">ALERT SETTINGS</div>
        <div class="toggle-switch" id="alertToggle"></div>
      </div>
      <div class="alert-row">
        <div class="alert-label">Temperature Max (°C):</div>
        <input type="number" id="tempMax" class="alert-input" value="35" min="0" max="50" step="0.5">
      </div>
      <div class="alert-row">
        <div class="alert-label">Humidity Min (%):</div>
        <input type="number" id="humMin" class="alert-input" value="30" min="0" max="100" step="1">
      </div>
      <div class="alert-row">
        <div class="alert-label">Humidity Max (%):</div>
        <input type="number" id="humMax" class="alert-input" value="70" min="0" max="100" step="1">
      </div>
      <div class="alert-row">
        <div class="alert-label">Gas Level Max:</div>
        <input type="number" id="mqMax" class="alert-input" value="700" min="0" max="1023" step="10">
      </div>
    </div>
  </div>

  <script>
    const tempVal = document.getElementById('tempVal');
    const humVal  = document.getElementById('humVal');
    const mqVal   = document.getElementById('mqVal');
    const tempBar = document.getElementById('tempBar');
    const humBar  = document.getElementById('humBar');
    const mqBar   = document.getElementById('mqBar');
    const refreshBtn = document.getElementById('refreshBtn');
    const alertBtn = document.getElementById('alertBtn');
    const alertPanel = document.getElementById('alertPanel');
    const alertToggle = document.getElementById('alertToggle');
    const tempMax = document.getElementById('tempMax');
    const humMin = document.getElementById('humMin');
    const humMax = document.getElementById('humMax');
    const mqMax = document.getElementById('mqMax');
    
    // Alert state
    let alertsEnabled = localStorage.getItem('alertsEnabled') === 'true';
    let lastBeepTime = 0;
    const beepInterval = 800; // ms between repetitive beeps
    let beepIntervalId = null;
    let activeAlerts = {temp: false, hum: false, mq: false};
    
    // Store last known good values to prevent flickering
    let lastGoodTemp = null;
    let lastGoodHum = null;
    let lastGoodMQ = null;
    
    // Load saved thresholds
    if(localStorage.getItem('tempMax')) tempMax.value = localStorage.getItem('tempMax');
    if(localStorage.getItem('humMin')) humMin.value = localStorage.getItem('humMin');
    if(localStorage.getItem('humMax')) humMax.value = localStorage.getItem('humMax');
    if(localStorage.getItem('mqMax')) mqMax.value = localStorage.getItem('mqMax');
    
    if(alertsEnabled) alertToggle.classList.add('active');
    
    // Beep function using Web Audio API - iOS compatible
    let audioContext = null;
    let audioEnabled = false;
    let audioInitialized = false;
    
    function initAudio() {
      if(!audioContext) {
        try {
          audioContext = new (window.AudioContext || window.webkitAudioContext)();
        } catch(e) {
          console.log('Audio context creation failed:', e);
          return false;
        }
      }
      if(audioContext.state === 'suspended') {
        audioContext.resume().then(() => {
          audioEnabled = true;
          audioInitialized = true;
          console.log('Audio enabled');
        }).catch(e => {
          console.log('Audio resume failed:', e);
        });
      } else if(audioContext.state === 'running') {
        audioEnabled = true;
        audioInitialized = true;
      }
      return audioEnabled;
    }
    
    function beep(frequency = 800, duration = 200) {
      if(!alertsEnabled) return;
      
      // For iOS, ensure audio is initialized
      if(!audioInitialized) {
        initAudio();
        // If still not initialized, try again after a short delay
        if(!audioEnabled) {
          setTimeout(() => {
            if(audioContext && audioContext.state === 'suspended') {
              audioContext.resume().then(() => {
                audioEnabled = true;
                audioInitialized = true;
              });
            }
          }, 100);
        }
        return;
      }
      
      if(!audioEnabled) return;
      
      try {
        const oscillator = audioContext.createOscillator();
        const gainNode = audioContext.createGain();
        
        oscillator.connect(gainNode);
        gainNode.connect(audioContext.destination);
        
        oscillator.frequency.value = frequency;
        oscillator.type = 'sine';
        gainNode.gain.setValueAtTime(0.3, audioContext.currentTime);
        gainNode.gain.exponentialRampToValueAtTime(0.01, audioContext.currentTime + duration / 1000);
        
        oscillator.start(audioContext.currentTime);
        oscillator.stop(audioContext.currentTime + duration / 1000);
      } catch(e) {
        console.log('Audio error:', e);
        audioEnabled = false;
      }
    }
    
    // Premium screen flash effect
    function screenFlash() {
      const flash = document.createElement('div');
      flash.className = 'screen-flash';
      document.body.appendChild(flash);
      setTimeout(() => flash.remove(), 800);
    }
    
    // Start repetitive beeping when alerts are active
    function startRepetitiveBeeps() {
      if(beepIntervalId) return; // Already beeping
      
      const hasActiveAlert = activeAlerts.temp || activeAlerts.hum || activeAlerts.mq;
      if(!hasActiveAlert) return;
      
      // Determine beep frequency based on active alert
      let frequency = 800;
      if(activeAlerts.temp) frequency = 1000;
      else if(activeAlerts.hum) frequency = 900;
      else if(activeAlerts.mq) frequency = 1200;
      
      beepIntervalId = setInterval(() => {
        if(activeAlerts.temp || activeAlerts.hum || activeAlerts.mq) {
          beep(frequency, 300);
          screenFlash(); // Premium flash on each beep
        } else {
          stopRepetitiveBeeps();
        }
      }, beepInterval);
    }
    
    // Stop repetitive beeping
    function stopRepetitiveBeeps() {
      if(beepIntervalId) {
        clearInterval(beepIntervalId);
        beepIntervalId = null;
      }
    }
    
    // Initialize audio on any user interaction (iOS requires user gesture)
    function enableAudioOnInteraction() {
      initAudio();
    }
    
    // Enable audio on any click or touch - iOS critical (but don't prevent default)
    document.addEventListener('click', enableAudioOnInteraction);
    document.addEventListener('touchstart', enableAudioOnInteraction);
    
    // Check alerts and trigger beeps
    function checkAlerts(t, h, mq) {
      if(!alertsEnabled || !isFinite(t) || !isFinite(h)) {
        activeAlerts = {temp: false, hum: false, mq: false};
        stopRepetitiveBeeps();
        return;
      }
      
      let hasNewAlert = false;
      
      // Check temperature
      if(t > parseFloat(tempMax.value)) {
        document.getElementById('tempTile').classList.add('alert');
        if(!activeAlerts.temp) {
          activeAlerts.temp = true;
          hasNewAlert = true;
          screenFlash(); // Premium flash on new alert
        }
      } else {
        document.getElementById('tempTile').classList.remove('alert');
        activeAlerts.temp = false;
      }
      
      // Check humidity
      if(h < parseFloat(humMin.value) || h > parseFloat(humMax.value)) {
        document.getElementById('humTile').classList.add('alert');
        if(!activeAlerts.hum) {
          activeAlerts.hum = true;
          hasNewAlert = true;
          screenFlash(); // Premium flash on new alert
        }
      } else {
        document.getElementById('humTile').classList.remove('alert');
        activeAlerts.hum = false;
      }
      
      // Check gas level
      if(mq > parseFloat(mqMax.value)) {
        document.getElementById('mqTile').classList.add('alert');
        if(!activeAlerts.mq) {
          activeAlerts.mq = true;
          hasNewAlert = true;
          screenFlash(); // Premium flash on new alert
        }
      } else {
        document.getElementById('mqTile').classList.remove('alert');
        activeAlerts.mq = false;
      }
      
      // Start/stop repetitive beeps based on active alerts
      if(activeAlerts.temp || activeAlerts.hum || activeAlerts.mq) {
        startRepetitiveBeeps();
      } else {
        stopRepetitiveBeeps();
      }
      
      // Immediate beep on new alert
      if(hasNewAlert) {
        if(activeAlerts.temp) beep(1000, 300);
        else if(activeAlerts.hum) beep(900, 300);
        else if(activeAlerts.mq) beep(1200, 400);
      }
    }

    async function fetchSensor(){
      try{
        const resp = await fetch('/sensor', {cache:'no-store'});
        if(!resp.ok) throw new Error('network');
        const j = await resp.json();
        let t = j.temperature;
        let h = j.humidity;
        let mq = j.mq;

        // Use last good values if current reading is invalid (prevents flickering)
        if(!isFinite(t) || t === null) {
          t = lastGoodTemp;
        } else {
          lastGoodTemp = t;
        }
        
        if(!isFinite(h) || h === null) {
          h = lastGoodHum;
        } else {
          lastGoodHum = h;
        }
        
        if(!isFinite(mq) || mq === null) {
          mq = lastGoodMQ;
        } else {
          lastGoodMQ = mq;
        }

        // Only update display if we have valid values
        if(t !== null && isFinite(t)) {
          tempVal.textContent = t.toFixed(1) + ' °C';
        } else {
          tempVal.textContent = '-- °C';
        }
        
        if(h !== null && isFinite(h)) {
          humVal.textContent = h.toFixed(0) + ' %';
        } else {
          humVal.textContent = '-- %';
        }
        
        if(mq !== null && isFinite(mq)) {
          mqVal.textContent = mq;
        } else {
          mqVal.textContent = '--';
        }

        // bars: map temp range (0..50) to 0..100%
        const tPct = Math.min(Math.max((t / 50) * 100, 0), 100);
        const hPct = Math.min(Math.max(h, 0), 100);
        const mqPct = Math.min(Math.max((mq / 1023) * 100, 0), 100);

        tempBar.style.width = tPct + '%';
        humBar.style.width = hPct + '%';
        mqBar.style.width = mqPct + '%';

        // color tweak: higher gas -> red color
        if (mqPct > 60) {
          mqBar.style.background = '#ff4444';
        } else {
          mqBar.style.background = '#ffffff';
        }
        
        // Check alerts (only if we have valid values)
        if(t !== null && h !== null && mq !== null) {
          checkAlerts(t, h, mq);
        }
      } catch(e){
        // Keep last known good values on error, don't show error immediately
        if(lastGoodTemp === null) tempVal.textContent = '-- °C';
        if(lastGoodHum === null) humVal.textContent = '-- %';
        if(lastGoodMQ === null) mqVal.textContent = 'err';
      }
    }

    // poll every 1000ms - smooth updates without flickering
    fetchSensor();
    let poll = setInterval(fetchSensor, 1000);

    refreshBtn.addEventListener('click', () => {
      enableAudioOnInteraction(); // Enable audio
      fetchSensor();
      refreshBtn.textContent = 'REFRESHING...';
      setTimeout(()=> refreshBtn.textContent = 'REFRESH', 800);
    });
    
    // Alert panel toggle
    alertBtn.addEventListener('click', () => {
      enableAudioOnInteraction(); // Enable audio
      alertPanel.classList.toggle('show');
      alertBtn.textContent = alertPanel.classList.contains('show') ? 'HIDE ALERTS' : 'ALERTS';
    });
    
    // Alert toggle switch
    alertToggle.addEventListener('click', () => {
      enableAudioOnInteraction(); // Enable audio on toggle
      alertsEnabled = !alertsEnabled;
      alertToggle.classList.toggle('active');
      localStorage.setItem('alertsEnabled', alertsEnabled);
      if(!alertsEnabled) {
        document.querySelectorAll('.tile').forEach(t => t.classList.remove('alert'));
        activeAlerts = {temp: false, hum: false, mq: false};
        stopRepetitiveBeeps();
      } else {
        // Test beep when enabling alerts (iOS)
        setTimeout(() => {
          if(audioEnabled) beep(600, 150);
        }, 300);
      }
    });
    
    // Save thresholds on input change
    [tempMax, humMin, humMax, mqMax].forEach(input => {
      input.addEventListener('change', () => {
        localStorage.setItem(input.id, input.value);
      });
    });

    document.querySelectorAll('.tile').forEach(t => {
      t.style.cursor = 'pointer';
      t.addEventListener('click', ()=> {
        t.style.transform = 'scale(0.98)';
        setTimeout(()=> t.style.transform = '', 120);
      });
    });
  </script>
</body>
</html>
)rawliteral";

// --------- End HTML ----------

void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleSensor() {
  // Return JSON of latest readings
  // read sensors at request time but prevent too fast successive reads
  unsigned long now = millis();
  if (now - lastRead > readInterval) {
    lastTemp = dht.readTemperature();
    lastHum = dht.readHumidity();
    lastMQ = analogRead(A0); // 0 - 1023
    lastRead = now;
  }
  String json = "{";
  if (isnan(lastTemp)) json += "\"temperature\":null,";
  else json += "\"temperature\":" + String(lastTemp,1) + ",";
  if (isnan(lastHum)) json += "\"humidity\":null,";
  else json += "\"humidity\":" + String(lastHum,0) + ",";
  json += "\"mq\":" + String(lastMQ);
  json += "}";
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  delay(50);
  dht.begin();

  // Start AP
  WiFi.softAP(ssid, password);
  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);

  server.on("/", handleRoot);
  server.on("/sensor", handleSensor);
  server.onNotFound([]() {
    server.send(404, "text/plain", "Not found");
  });

  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
}