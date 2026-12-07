#include "html_pages.h"

// Main control page HTML with weather forecast and external sensor panel
const char MAIN_PAGE_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML>
<html>
<head>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <meta charset="UTF-8">
    <title>HedyHydro Summer Control</title>
    <style>
        *{margin:0;padding:0;box-sizing:border-box;}
        body{font-family:'Segoe UI',Tahoma,Geneva,Verdana,sans-serif;background:linear-gradient(135deg,#667eea 0%,#764ba2 100%);min-height:100vh;padding:20px;}
        .container{max-width:1200px;margin:0 auto;}
        h1{text-align:center;color:white;margin-bottom:30px;font-size:2.5em;text-shadow:2px 2px 4px rgba(0,0,0,0.3);}
        
        .sensor-panel{background:white;border-radius:20px;padding:25px;margin-bottom:30px;box-shadow:0 10px 30px rgba(0,0,0,0.2);}
        .sensor-title{font-size:1.5em;color: #333;margin-bottom:20px;text-align:center;font-weight:bold;}
        .sensor-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(250px,1fr));gap:20px;}
        .sensor-card{background:linear-gradient(135deg,#667eea 0%,#764ba2 100%);padding:20px;border-radius:15px;text-align:center;color:white;}
        .sensor-label{font-size:1.1em;opacity:0.9;margin-bottom:10px;}
        .sensor-value{font-size:2.5em;font-weight:bold;}
        .sensor-unit{font-size:0.8em;opacity:0.8;}
        
        .weather-panel{background:white;border-radius:20px;padding:25px;margin-bottom:30px;box-shadow:0 10px 30px rgba(0,0,0,0.2);}
        .weather-title{font-size:1.5em;color:#333;margin-bottom:20px;text-align:center;font-weight:bold;}
        .weather-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(250px,1fr));gap:20px;}
        .weather-card{background:linear-gradient(135deg,#667eea 0%,#764ba2 100%);padding:20px;border-radius:15px;text-align:center;color:white;}
        .weather-icon{font-size:3em;margin-bottom:10px;}
        .weather-value{font-size:1.5em;font-weight:bold;}
        .weather-trend{font-size:0.9em;opacity:0.9;margin-top:5px;}
        .trend-up{color:#a5d6a7;}
        .trend-down{color:#ef9a9a;}
        .trend-steady{color:#fff59d;}
        .trend-value{font-size:1.1em;font-weight:bold;margin-top:8px;}
        
        .controls-panel{background:white;border-radius:20px;padding:25px;box-shadow:0 10px 30px rgba(0,0,0,0.2);}
        .controls-title{font-size:1.5em;color:#333;margin-bottom:20px;text-align:center;font-weight:bold}
        .controls-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(250px,1fr));gap:20px;}
        .control-card{background:#f5f5f5;padding:20px;border-radius:15px;text-align:center;transition:transform 0.3s;}
        .control-card:hover{transform:translateY(-5px);}
        .control-name{font-size:1.2em;color:#333;margin-bottom:15px;font-weight:bold;}
        
        .toggle-btn{padding:12px 24px;font-size:1em;border:none;border-radius:25px;cursor:pointer;transition:all 0.3s;font-weight:bold;margin:5px;min-width:120px;}
        .toggle-on{background-color:#4CAF50;color:white;box-shadow:0 2px 5px rgba(76,175,80,0.3);}
        .toggle-off{background-color:#f44336;color:white;box-shadow:0 2px 5px rgba(244,67,54,0.3);}
        .toggle-btn:hover{transform:scale(1.05);}
        
        .status{display:inline-block;width:10px;height:10px;border-radius:50%;margin-left:10px;}
        .status-on{background-color:#4CAF50;box-shadow:0 0 5px #4CAF50;}
        .status-off{background-color:#f44336;}
        
        .refresh-info{text-align:center;margin-top:20px;color:white;font-size:0.9em;}
        .ota-link{text-align:center;margin-top:10px;}
        .ota-link a{color:white;text-decoration:none;font-size:0.9em;opacity:0.8;}
        .ota-link a:hover{opacity:1;}
        i { margin-right: 8px; }
        
        .external-badge{background:#4CAF50;color:white;font-size:0.7em;padding:2px 8px;border-radius:12px;display:inline-block;margin-left:10px;}
        
        @media (max-width:768px){.sensor-value{font-size:1.8em;}.toggle-btn{padding:10px 20px;min-width:100px;}}
    </style>
    <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.4.0/css/all.min.css">
    <script>
        let isInteractingWithSlider = false;
        let sliderTimeout = null;
        
        function updateData() {
            if (isInteractingWithSlider) return;
            
            fetch('/data')
                .then(response => response.json())
                .then(data => {
                    // ============================================
                    // INTERNAL SENSOR DATA (Greenhouse)
                    // ============================================
                    document.getElementById('temperature').innerHTML = data.temperature.toFixed(1);
                    document.getElementById('humidity').innerHTML = data.humidity.toFixed(1);
                    document.getElementById('pressure').innerHTML = data.pressure.toFixed(1);
                    
                    // ============================================
                    // EXTERNAL SENSOR DATA (Outdoor)
                    // ============================================
                    if (data.external_temperature !== undefined) {
                        document.getElementById('external_temperature').innerHTML = data.external_temperature.toFixed(1);
                        document.getElementById('external_humidity').innerHTML = data.external_humidity.toFixed(1);
                        document.getElementById('external_pressure').innerHTML = data.external_pressure.toFixed(1);
                    } else {
                        document.getElementById('external_temperature').innerHTML = '--';
                        document.getElementById('external_humidity').innerHTML = '--';
                        document.getElementById('external_pressure').innerHTML = '--';
                    }
                    
                    // ============================================
                    // WEATHER FORECAST
                    // ============================================
                    if (data.weather) {
                        document.getElementById('weatherForecast').innerHTML = data.weather.forecast;
                        document.getElementById('weatherIcon').innerHTML = data.weather.icon;
                        document.getElementById('weatherIcon').style.fontSize = '3em';
                        
                        const trendElem = document.getElementById('weatherTrend3h');
                        const trend3h = data.weather.trend3h;
                        if (trend3h > 0) {
                            trendElem.className = 'weather-trend trend-up';
                            trendElem.innerHTML = '↑ ' + trend3h.toFixed(1) + ' hPa (3h)';
                        } else if (trend3h < 0) {
                            trendElem.className = 'weather-trend trend-down';
                            trendElem.innerHTML = '↓ ' + Math.abs(trend3h).toFixed(1) + ' hPa (3h)';
                        } else {
                            trendElem.className = 'weather-trend trend-steady';
                            trendElem.innerHTML = '→ 0.0 hPa (3h)';
                        }
                        
                        const trend1hElem = document.getElementById('trend1h');
                        const trend1h = data.weather.trend1h;
                        if (trend1h > 0) {
                            trend1hElem.innerHTML = '↑ +' + trend1h.toFixed(1) + ' hPa';
                            trend1hElem.style.color = '#a5d6a7';
                        } else if (trend1h < 0) {
                            trend1hElem.innerHTML = '↓ ' + trend1h.toFixed(1) + ' hPa';
                            trend1hElem.style.color = '#ef9a9a';
                        } else {
                            trend1hElem.innerHTML = '→ 0.0 hPa';
                            trend1hElem.style.color = '#fff59d';
                        }
                        
                        const trend6hElem = document.getElementById('trend6h');
                        const trend6h = data.weather.trend6h;
                        if (trend6h > 0) {
                            trend6hElem.innerHTML = '↑ +' + trend6h.toFixed(1) + ' hPa';
                            trend6hElem.style.color = '#a5d6a7';
                        } else if (trend6h < 0) {
                            trend6hElem.innerHTML = '↓ ' + trend6h.toFixed(1) + ' hPa';
                            trend6hElem.style.color = '#ef9a9a';
                        } else {
                            trend6hElem.innerHTML = '→ 0.0 hPa';
                            trend6hElem.style.color = '#fff59d';
                        }
                    }
                    
                    // SD card status
                    if (data.sdCardReady) {
                        document.getElementById('sdStatus').innerHTML = '✅ SD Card Ready';
                        document.getElementById('sdStatus').style.color = '#4CAF50';
                    } else {
                        document.getElementById('sdStatus').innerHTML = '❌ No SD Card';
                        document.getElementById('sdStatus').style.color = '#f44336';
                    }
                    
                    // Relay states
                    updateToggleButton('fan', data.fan);
                    updateToggleButton('exhaust', data.exhaust);
                    updateToggleButton('tank', data.tank);
                    updateToggleButton('fog', data.fog);
                    updateToggleButton('blynk', data.blynkConnected);
                    updateToggleButton('autofan', data.autofan);
                    
                    // Setpoints
                    if (!isInteractingWithSlider && data.tempOn) {
                        document.getElementById('tempOnValue').innerHTML = data.tempOn;
                        document.getElementById('tempOnSlider').value = data.tempOn;
                        document.getElementById('tempOffValue').innerHTML = data.tempOff;
                        document.getElementById('tempOffSlider').value = data.tempOff;
                    }
                })
                .catch(error => console.error('Error:', error));
        }
        
        function updateToggleButton(device, state) {
            const btn = document.getElementById(`btn-${device}`);
            const status = document.getElementById(`status-${device}`);
            if (!btn) return;
            
            if (state === 1 || state === true) {
                if (device === 'blynk') {
                    btn.innerHTML = 'Disconnect Blynk';
                } else if (device === 'autofan') {
                    btn.innerHTML = 'Auto Fan: ON';
                    btn.style.backgroundColor = '#4CAF50';
                } else {
                    btn.innerHTML = 'Turn OFF';
                }
                btn.className = 'toggle-btn toggle-off';
                if(status) status.className = 'status status-on';
            } else {
                if (device === 'blynk') {
                    btn.innerHTML = 'Connect Blynk';
                } else if (device === 'autofan') {
                    btn.innerHTML = 'Auto Fan: OFF';
                    btn.style.backgroundColor = '#f44336';
                } else {
                    btn.innerHTML = 'Turn ON';
                }
                btn.className = 'toggle-btn toggle-on';
                if(status) status.className = 'status status-off';
            }
        }
        
        function control(device) {
            const btn = document.getElementById(`btn-${device}`);
            let currentState;
            let action;
            
            if (device === 'blynk') {
                currentState = btn.innerHTML === 'Disconnect Blynk';
                action = currentState ? 'disconnect' : 'connect';
                fetch(`/blynk?action=${action}`)
                    .then(response => response.json())
                    .then(data => { if (data.success) updateData(); })
                    .catch(error => console.error('Error:', error));
            } else if (device === 'autofan') {
                toggleAutoFan();
            } else {
                currentState = btn.innerHTML === 'Turn OFF';
                action = currentState ? 'off' : 'on';
                fetch(`/${device}?state=${action}`)
                    .then(response => response.json())
                    .then(data => { if (data.success) updateData(); })
                    .catch(error => console.error('Error:', error));
            }
        }
        
        function toggleBlynk() {
            const btn = document.getElementById('btn-blynk');
            const isConnected = btn.innerHTML === 'Disconnect Blynk';
            const action = isConnected ? 'disconnect' : 'connect';
            fetch(`/blynk?action=${action}`)
                .then(response => response.json())
                .then(data => { if (data.success) updateData(); })
                .catch(error => console.error('Error:', error));
        }
        
        function toggleAutoFan() {
            const btn = document.getElementById('btn-autofan');
            const isEnabled = btn.innerHTML === 'Auto Fan: ON';
            const action = isEnabled ? 'off' : 'on';
            fetch(`/autofan?state=${action}`)
                .then(response => response.json())
                .then(data => {
                    if (data.success) {
                        if (data.autofan === 1) {
                            btn.innerHTML = 'Auto Fan: ON';
                            btn.className = 'toggle-btn toggle-off';
                            btn.style.backgroundColor = '#4CAF50';
                            const status = document.getElementById('status-autofan');
                            if(status) status.className = 'status status-on';
                        } else {
                            btn.innerHTML = 'Auto Fan: OFF';
                            btn.className = 'toggle-btn toggle-on';
                            btn.style.backgroundColor = '#f44336';
                            const status = document.getElementById('status-autofan');
                            if(status) status.className = 'status status-off';
                        }
                        updateData();
                    }
                })
                .catch(error => console.error('Error:', error));
        }
        
        function startSliderInteraction() {
            isInteractingWithSlider = true;
            if (sliderTimeout) clearTimeout(sliderTimeout);
        }
        
        function endSliderInteraction() {
            if (sliderTimeout) clearTimeout(sliderTimeout);
            sliderTimeout = setTimeout(() => {
                isInteractingWithSlider = false;
                updateData();
            }, 2000);
        }
        
        function updateSetpoints() {
            const onTemp = document.getElementById('tempOnSlider').value;
            const offTemp = document.getElementById('tempOffSlider').value;
            const statusDiv = document.getElementById('setpointStatus');
            
            if (parseFloat(onTemp) <= parseFloat(offTemp)) {
                statusDiv.innerHTML = '⚠️ ERROR: ON temperature must be greater than OFF temperature';
                statusDiv.style.color = '#f44336';
                return;
            }
            
            statusDiv.innerHTML = 'Updating setpoints...';
            statusDiv.style.color = '#666';
            
            fetch(`/setpoints?on=${onTemp}&off=${offTemp}`)
                .then(response => response.json())
                .then(data => {
                    if (data.success) {
                        statusDiv.innerHTML = '✓ Setpoints updated! Fan ON at ' + data.on + '°C, OFF at ' + data.off + '°C';
                        statusDiv.style.color = '#4CAF50';
                        setTimeout(() => { statusDiv.innerHTML = ''; }, 3000);
                        updateData();
                    } else {
                        statusDiv.innerHTML = '❌ Error: ' + data.message;
                        statusDiv.style.color = '#f44336';
                    }
                })
                .catch(error => {
                    statusDiv.innerHTML = '❌ Network error';
                    statusDiv.style.color = '#f44336';
                });
        }
        
        document.addEventListener('DOMContentLoaded', function() {
            const onSlider = document.getElementById('tempOnSlider');
            const offSlider = document.getElementById('tempOffSlider');
            const onValue = document.getElementById('tempOnValue');
            const offValue = document.getElementById('tempOffValue');
            
            if (onSlider) {
                onSlider.addEventListener('input', function() { onValue.innerHTML = this.value; });
                onSlider.addEventListener('mousedown', startSliderInteraction);
                onSlider.addEventListener('touchstart', startSliderInteraction);
                onSlider.addEventListener('mouseup', endSliderInteraction);
                onSlider.addEventListener('touchend', endSliderInteraction);
                
                offSlider.addEventListener('input', function() { offValue.innerHTML = this.value; });
                offSlider.addEventListener('mousedown', startSliderInteraction);
                offSlider.addEventListener('touchstart', startSliderInteraction);
                offSlider.addEventListener('mouseup', endSliderInteraction);
                offSlider.addEventListener('touchend', endSliderInteraction);
            }
        });
        
        setInterval(updateData, 3000);
        window.onload = updateData;
    </script>
</head>
<body>
    <div class="container">
        <h1>🌱 HedyHydro PRO 2027 Control System</h1>
        
        <!-- ============================================ -->
        <!-- INTERNAL SENSOR PANEL (Greenhouse) -->
        <!-- ============================================ -->
        <div class="sensor-panel">
            <div class="sensor-title">🏠 Internal Environment (Greenhouse)</div>
            <div class="sensor-grid">
                <div class="sensor-card">
                    <div class="sensor-label">💾 SD Card</div>
                    <div class="sensor-value" style="font-size: 1.2em;" id="sdStatus">--</div>
                </div>
                <div class="sensor-card">
                    <div class="sensor-label">🌡️ Temperature</div>
                    <div class="sensor-value"><span id="temperature">--</span><span class="sensor-unit">°C</span></div>
                </div>
                <div class="sensor-card">
                    <div class="sensor-label">💧 Humidity</div>
                    <div class="sensor-value"><span id="humidity">--</span><span class="sensor-unit">%</span></div>
                </div>
                <div class="sensor-card">
                    <div class="sensor-label">📊 Pressure</div>
                    <div class="sensor-value"><span id="pressure">--</span><span class="sensor-unit">hPa</span></div>
                </div>
            </div>
        </div>
        
        <!-- ============================================ -->
        <!-- EXTERNAL SENSOR PANEL (Outdoor) - SAME STYLE -->
        <!-- ============================================ -->
        <div class="sensor-panel">
            <div class="sensor-title">
                🌤️ External Environment (Outdoor)
                <span class="external-badge">Weather Source</span>
            </div>
            <div class="sensor-grid">
                <div class="sensor-card">
                    <div class="sensor-label">🌡️ External Temperature</div>
                    <div class="sensor-value"><span id="external_temperature">--</span><span class="sensor-unit">°C</span></div>
                </div>
                <div class="sensor-card">
                    <div class="sensor-label">💧 External Humidity</div>
                    <div class="sensor-value"><span id="external_humidity">--</span><span class="sensor-unit">%</span></div>
                </div>
                <div class="sensor-card">
                    <div class="sensor-label">📊 External Pressure</div>
                    <div class="sensor-value"><span id="external_pressure">--</span><span class="sensor-unit">hPa</span></div>
                </div>
            </div>
        </div>
        
        <!-- ============================================ -->
        <!-- WEATHER FORECAST PANEL -->
        <!-- ============================================ -->
        <div class="weather-panel">
            <div class="weather-title">🌤️ Weather Forecast (Based on External Sensor)</div>
            <div class="weather-grid">
                <div class="weather-card">
                    <div class="weather-icon" id="weatherIcon">?</div>
                    <div class="weather-value" id="weatherForecast">Loading...</div>
                    <div class="weather-trend" id="weatherTrend3h">--</div>
                </div>
                <div class="weather-card">
                    <div class="sensor-label">📈 Pressure Trends</div>
                    <div class="trend-value" id="trend1h">1h: --</div>
                    <div class="trend-value" id="trend3h">3h: --</div>
                    <div class="trend-value" id="trend6h">6h: --</div>
                </div>
            </div>
        </div>
        
        <!-- ============================================ -->
        <!-- CONTROLS PANEL -->
        <!-- ============================================ -->
        <div class="controls-panel">
            <div class="controls-title">⚙️ System Controls</div>
            <div class="controls-grid">
                <div class="control-card">
                    <div class="control-name">💨 Circulation Fan<span id="status-fan" class="status status-off"></span></div>
                    <button class="toggle-btn toggle-off" id="btn-fan" onclick="control('fan')">Turn ON</button>
                </div>
                <div class="control-card">
                    <div class="control-name"><i class="fas fa-thermometer-half"></i> Auto Fan Control<span id="status-autofan" class="status status-off"></span></div>
                    <button class="toggle-btn toggle-on" id="btn-autofan" onclick="toggleAutoFan()">Auto Fan: ON</button>
                </div>
                <div class="control-card">
                    <div class="control-name">🌬️ Exhaust Fan<span id="status-exhaust" class="status status-off"></span></div>
                    <button class="toggle-btn toggle-off" id="btn-exhaust" onclick="control('exhaust')">Turn ON</button>
                </div>
                <div class="control-card">
                    <div class="control-name">🧪 Tank Fill<span id="status-tank" class="status status-off"></span></div>
                    <button class="toggle-btn toggle-off" id="btn-tank" onclick="control('tank')">Turn ON</button>
                </div>
                <div class="control-card">
                    <div class="control-name"><i class="fas fa-temperature-high"></i> Temperature Setpoints</div>
                    <div class="info-note" style="margin-bottom: 15px; font-size: 0.85em;">🌡️ Fan ON when temperature reaches</div>
                    <div style="margin-bottom: 10px;">
                        <label style="display: block; margin-bottom: 5px;">Fan ON at: <span id="tempOnValue">28</span>°C</label>
                        <input type="range" id="tempOnSlider" min="20" max="40" step="0.5" value="28" style="width: 100%; margin-bottom: 15px;">
                    </div>
                    <div class="info-note" style="margin-bottom: 15px; font-size: 0.85em;">🌡️ Fan OFF when temperature drops</div>
                    <div style="margin-bottom: 15px;">
                        <label style="display: block; margin-bottom: 5px;">Fan OFF at: <span id="tempOffValue">26</span>°C</label>
                        <input type="range" id="tempOffSlider" min="18" max="38" step="0.5" value="26" style="width: 100%;">
                    </div>
                    <button class="btn-primary" id="btn-setpoints" onclick="updateSetpoints()" style="padding: 10px; border-radius: 8px;">Apply Setpoints</button>
                    <div id="setpointStatus" style="margin-top: 10px; font-size: 0.8em; color: #666;"></div>
                </div>  
                <div class="control-card">
                    <div class="control-name">🌫️ Fog System<span id="status-fog" class="status status-off"></span></div>
                    <button class="toggle-btn toggle-off" id="btn-fog" onclick="control('fog')">Turn ON</button>
                </div>
                <div class="control-card">
                    <div class="control-name"><i class="fas fa-cloud"></i> Blynk Connection<span id="status-blynk" class="status status-off"></span></div>
                    <button class="toggle-btn toggle-off" id="btn-blynk" onclick="toggleBlynk()">Connect Blynk</button>
                </div>
            </div>
        </div>
        
        <div class="refresh-info">🔄 Data updates automatically every 3 seconds</div>
        <div class="ota-link">🔧 <a href="/ota">Firmware Update Portal</a></div>
        <div class="ota-link">📥 <a href="/download_log">Download Sensor Log (CSV)</a></div>
    </div>
</body>
</html>
)rawliteral";

const char OTA_STYLE_CSS[] PROGMEM = R"rawliteral(
<style>
 *{margin:0;padding:0;box-sizing:border-box;}
 body{font-family:'Segoe UI',Tahoma,Geneva,Verdana,sans-serif;background:linear-gradient(135deg,#667eea 0%,#764ba2 100%);min-height:100vh;padding:20px;}
 .container{max-width:600px;margin:0 auto;}
 .card{background:white;border-radius:16px;box-shadow:0 20px 60px rgba(0,0,0,0.3);overflow:hidden;margin-bottom:20px;}
 .card-header{background:linear-gradient(135deg,#667eea 0%,#764ba2 100%);color:white;padding:20px 30px;}
 .card-header h1{font-size:24px;margin-bottom:5px;}
 .card-header p{opacity:0.9;font-size:14px;}
 .card-body{padding:30px;}
 .info-section{background:#f8f9fa;border-radius:12px;padding:20px;margin-bottom:25px;}
 .info-item{display:flex;justify-content:space-between;padding:8px 0;border-bottom:1px solid #e9ecef;}
 .info-item:last-child{border-bottom:none;}
 .info-label{font-weight:600;color:#495057;}
 .info-value{color:#667eea;font-family:monospace;}
 .upload-area{border:2px dashed #dee2e6;border-radius:12px;padding:30px;text-align:center;cursor:pointer;transition:all 0.3s;margin-bottom:20px;}
 .upload-area:hover{border-color:#667eea;background:#f8f9fa;}
 .upload-area.dragover{border-color:#667eea;background:#e7f1ff;}
 .upload-icon{font-size:48px;color:#6c757d;margin-bottom:10px;}
 .upload-text{color:#6c757d;font-size:14px;}
 .file-info{background:#e7f1ff;border-radius:8px;padding:10px;margin-top:10px;display:none;}
 .progress-container{display:none;margin:20px 0;}
 .progress-bar{width:100%;height:30px;background:#e9ecef;border-radius:15px;overflow:hidden;position:relative;}
 .progress-fill{height:100%;background:linear-gradient(90deg,#667eea,#764ba2);width:0%;transition:width 0.3s;display:flex;align-items:center;justify-content:center;color:white;font-size:12px;font-weight:bold;}
 .btn{width:100%;padding:12px;border:none;border-radius:8px;font-size:16px;font-weight:600;cursor:pointer;transition:all 0.3s;}
 .btn-primary{background:linear-gradient(135deg,#667eea 0%,#764ba2 100%);color:white;}
 .btn-primary:hover{transform:translateY(-2px);box-shadow:0 5px 15px rgba(102,126,234,0.4);}
 .btn-danger{background:#dc3545;color:white;}
 .btn-danger:hover{background:#c82333;}
 .btn-secondary{background:#6c757d;color:white;margin-top:10px;}
 .alert{padding:12px 16px;border-radius:8px;margin-bottom:20px;display:none;}
 .alert-success{background:#d4edda;color:#155724;border:1px solid #c3e6cb;}
 .alert-danger{background:#f8d7da;color:#721c24;border:1px solid #f5c6cb;}
 .login-form input{width:100%;padding:12px;margin-bottom:15px;border:1px solid #dee2e6;border-radius:8px;font-size:14px;}
 .login-form input:focus{outline:none;border-color:#667eea;}
 .security-badge{background:#28a745;color:white;padding:4px 8px;border-radius:4px;font-size:12px;display:inline-block;}
 @media (max-width:768px){.card-body{padding:20px;}}
</style>
)rawliteral";

const char OTA_LOGIN_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head><meta name="viewport" content="width=device-width, initial-scale=1"><title>OTA Update - HydroHedy</title>{{STYLE}}</head>
<body><div class="container"><div class="card"><div class="card-header"><h1>🔧 OTA Firmware Update</h1><p>Secure Update Portal</p></div>
<div class="card-body"><form class="login-form" method="POST" action="/ota/login"><input type="text" name="username" placeholder="Username" required>
<input type="password" name="password" placeholder="Password" required><button type="submit" class="btn btn-primary">Login</button></form>
<div style="margin-top:20px;text-align:center;font-size:12px;color:#6c757d;"><span class="security-badge">🔒 Secure Connection</span>
<span class="security-badge" style="background:#6c757d;">⚠️ Authorized Access Only</span></div></div></div></div></body></html>
)rawliteral";

const char OTA_DASHBOARD_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head><meta name="viewport" content="width=device-width, initial-scale=1"><title>OTA Update - HydroHedy</title>{{STYLE}}</head>
<body><div class="container"><div class="card"><div class="card-header"><h1>🔧 OTA Firmware Update</h1><p>Secure Update Portal</p></div>
<div class="card-body"><div id="alert" class="alert" style="display:none;"></div>
<div class="info-section"><h3>📊 System Information</h3>
<div class="info-item"><span class="info-label">Current Firmware:</span><span class="info-value">{{VERSION}}</span></div>
<div class="info-item"><span class="info-label">Build Date:</span><span class="info-value">{{DATE}}</span></div>
<div class="info-item"><span class="info-label">Features:</span><span class="info-value">{{FEATURES}}</span></div>
<div class="info-item"><span class="info-label">Device Hostname:</span><span class="info-value">{{HOSTNAME}}</span></div>
<div class="info-item"><span class="info-label">IP Address:</span><span class="info-value">{{IP}}</span></div>
<div class="info-item"><span class="info-label">Free Heap:</span><span class="info-value" id="freeHeap"></span></div>
<div class="info-item"><span class="info-label">Uptime:</span><span class="info-value" id="uptime"></span></div></div>
<div class="upload-area" id="uploadArea"><div class="upload-icon">📁</div><div class="upload-text">Click or drag firmware file here (.bin)</div><input type="file" id="fileInput" accept=".bin" style="display:none;"></div>
<div id="fileInfo" class="file-info"></div><div id="progressContainer" class="progress-container" style="display:none;"><div class="progress-bar"><div class="progress-fill" id="progressFill">0%</div></div>
<div style="text-align:center;margin-top:10px;"><span id="uploadStatus">Ready to upload</span></div></div>
<button class="btn btn-primary" id="updateBtn" style="display:none;">Update Firmware</button>
<button class="btn btn-secondary" id="backToControlBtn">Back to Control Panel</button>
<button class="btn btn-danger" id="logoutBtn" style="margin-top:10px;">Logout</button></div></div></div>
<script>
let selectedFile=null;
function updateSystemInfo(){fetch('/ota/api/system').then(r=>r.json()).then(d=>{document.getElementById('freeHeap').textContent=d.freeHeap+' bytes';document.getElementById('uptime').textContent=d.uptime;}).catch(e=>console.error(e));}
function formatBytes(b){if(b===0)return'0 Bytes';const k=1024,sizes=['Bytes','KB','MB','GB'],i=Math.floor(Math.log(b)/Math.log(k));return parseFloat((b/Math.pow(k,i)).toFixed(2))+' '+sizes[i];}
function showAlert(msg,type){const a=document.getElementById('alert');a.textContent=msg;a.className='alert alert-'+type;a.style.display='block';setTimeout(()=>{a.style.display='none';},5000);}
const uploadArea=document.getElementById('uploadArea'),fileInput=document.getElementById('fileInput'),fileInfo=document.getElementById('fileInfo'),updateBtn=document.getElementById('updateBtn'),progressContainer=document.getElementById('progressContainer'),progressFill=document.getElementById('progressFill'),uploadStatus=document.getElementById('uploadStatus');
uploadArea.addEventListener('click',()=>fileInput.click());
uploadArea.addEventListener('dragover',(e)=>{e.preventDefault();uploadArea.classList.add('dragover');});
uploadArea.addEventListener('dragleave',()=>{uploadArea.classList.remove('dragover');});
uploadArea.addEventListener('drop',(e)=>{e.preventDefault();uploadArea.classList.remove('dragover');if(e.dataTransfer.files.length>0)handleFile(e.dataTransfer.files[0]);});
fileInput.addEventListener('change',(e)=>{if(e.target.files.length>0)handleFile(e.target.files[0]);});
function handleFile(f){if(!f.name.endsWith('.bin')){showAlert('Please select a .bin firmware file','danger');return;}
selectedFile=f;fileInfo.innerHTML=`<strong>Selected:</strong> ${f.name}<br><strong>Size:</strong> ${formatBytes(f.size)}`;fileInfo.style.display='block';updateBtn.style.display='block';}
updateBtn.addEventListener('click',()=>{if(!selectedFile)return;const fd=new FormData();fd.append('firmware',selectedFile);updateBtn.disabled=true;progressContainer.style.display='block';
const xhr=new XMLHttpRequest();xhr.open('POST','/ota/update',true);
xhr.upload.addEventListener('progress',(e)=>{if(e.lengthComputable){const p=(e.loaded/e.total)*100;progressFill.style.width=p+'%';progressFill.textContent=Math.round(p)+'%';uploadStatus.textContent=`Uploading: ${Math.round(p)}%`;}});
xhr.onload=()=>{if(xhr.status===200){try{const r=JSON.parse(xhr.responseText);if(r.success){showAlert('Update successful! Device will reboot in 5 seconds...','success');uploadStatus.textContent='Update successful! Rebooting...';setTimeout(()=>{window.location.href='/';},5000);}else{showAlert('Update failed: '+r.message,'danger');updateBtn.disabled=false;uploadStatus.textContent='Update failed';}}catch(e){showAlert('Update failed! Invalid response.','danger');updateBtn.disabled=false;uploadStatus.textContent='Update failed';}}else{showAlert('Update failed! Server error.','danger');updateBtn.disabled=false;uploadStatus.textContent='Update failed';}};
xhr.onerror=()=>{if(progressFill.style.width==='100%'){showAlert('Update completed! Device is rebooting...','success');uploadStatus.textContent='Update successful! Rebooting...';setTimeout(()=>{window.location.href='/';},5000);}else{showAlert('Network error during update','danger');updateBtn.disabled=false;uploadStatus.textContent='Update failed';}};
xhr.send(fd);});
document.getElementById('logoutBtn').addEventListener('click',()=>{fetch('/ota/logout').then(()=>window.location.href='/');});
document.getElementById('backToControlBtn').addEventListener('click',()=>{window.location.href='/';});
updateSystemInfo();setInterval(updateSystemInfo,5000);
</script></body></html>
)rawliteral";