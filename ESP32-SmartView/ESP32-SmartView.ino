#include <Arduino.h>            
#include <WiFi.h>               
#include <ESPAsyncWebServer.h>  
#include <Preferences.h>        // <--- BIBLIOTECA DE MEMÓRIA

const char* ssid = "ESP32-SmartView";
const char* password = "12345678";

const int ledPlaca = 2;         
const int ledVerde = 12;        
const int ledAmarelo = 14;      
const int ledVermelho = 27;     
const int potPin = 34;          

int limiteMin;
int limiteMax;

AsyncWebServer server(80);
Preferences preferencias;       // <--- CRIA O OBJETO DE MEMÓRIA

String montarPagina() {
  // (O código HTML permanece o mesmo do anterior para manter o BarGraph)
  String html = "<html><head><title>SmartView I/O</title>";
  html += "<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no'>";
  html += "<style>body{text-align:center;font-family:sans-serif;margin:0;padding:10px;background-color:#1a1a1a;color:white;}";
  html += "h1{font-size:22px;margin:15px 0;color:#00d4ff;} .barra-container{width:90%;max-width:400px;height:40px;background-color:#333;border-radius:20px;margin:20px auto;border:2px solid #555;overflow:hidden;}";
  html += ".barra-progresso{width:0%;height:100%;background-color:#4dff88;transition:0.3s;border-radius:15px;} .container{display:flex;justify-content:center;gap:15px;width:95%;max-width:400px;margin:15px auto;}";
  html += ".btn{height:60px;flex:1;font-size:16px;font-weight:bold;color:white;border-radius:12px;border:none;cursor:pointer;} .on{background-color:#28a745;} .off{background-color:#dc3545;}";
  html += ".monitor{width:95%;max-width:400px;padding:20px;border-radius:20px;margin:15px auto;background:#2a2a2a;border:2px solid #444;} input{width:90px;height:40px;font-size:18px;text-align:center;margin:5px;border-radius:8px;border:none;}";
  html += ".bg-bom{background-color:#4dff88;} .bg-medio{background-color:#ffff66;} .bg-ruim{background-color:#ff4d4d;}</style></head><body>";
  html += "<h1>SMARTVIEW I/O</h1><div class='container'><button class='btn on' onclick=\"fetch('/on')\">LIGAR</button><button class='btn off' onclick=\"fetch('/off')\">DESLIGAR</button></div>";
  html += "<div class='barra-container'><div id='minhaBarra' class='barra-progresso'></div></div><div id='painel' class='monitor'><div id='valorPot' style='font-size:55px;font-weight:bold;'>0</div><p id='statusText'>Lendo Sensor...</p></div>";
  html += "<div style='background:#333;padding:15px;border-radius:15px;width:95%;max-width:400px;margin:auto;'>Mín: <input type='number' id='minInput' value='" + String(limiteMin) + "' onchange='enviarLimites()'>";
  html += " Máx: <input type='number' id='maxInput' value='" + String(limiteMax) + "' onchange='enviarLimites()'></div>";
  html += "<script>function enviarLimites(){ let min=document.getElementById('minInput').value; let max=document.getElementById('maxInput').value; fetch('/set?min='+min+'&max='+max); }";
  html += "setInterval(function(){ fetch('/valor').then(r=>r.json()).then(data=>{ document.getElementById('valorPot').innerHTML = data.val; let b = document.getElementById('minhaBarra'); let s = document.getElementById('statusText');";
  html += "let largura = (data.val / 4095) * 100; b.style.width = largura + '%'; if(data.cor=='vermelho'){ b.className='barra-progresso bg-ruim'; s.innerHTML='ALERTA!'; } else if(data.cor=='amarelo'){ b.className='barra-progresso bg-medio'; s.innerHTML='ATENÇÃO!'; } else { b.className='barra-progresso bg-bom'; s.innerHTML='SISTEMA NORMAL'; } }); }, 1000);</script></body></html>";
  return html;
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPlaca, OUTPUT); pinMode(ledVerde, OUTPUT); pinMode(ledAmarelo, OUTPUT); pinMode(ledVermelho, OUTPUT);

  // --- INICIALIZA A MEMÓRIA ---
  preferencias.begin("ajustes", false); // Abre o "arquivo" ajustes
  limiteMin = preferencias.getInt("min", 1000); // Tenta ler "min", se não existir usa 1000
  limiteMax = preferencias.getInt("max", 3000); // Tenta ler "max", se não existir usa 3000
  Serial.println("Limites carregados da memória!");

  WiFi.softAP(ssid, password);

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){ 
    request->send(200, "text/html", montarPagina()); 
  });

  server.on("/on", HTTP_GET, [](AsyncWebServerRequest *request){
    digitalWrite(ledPlaca, HIGH); request->send(200);
  });

  server.on("/off", HTTP_GET, [](AsyncWebServerRequest *request){
    digitalWrite(ledPlaca, LOW); request->send(200);
  });

  server.on("/set", HTTP_GET, [](AsyncWebServerRequest *request){
    if(request->hasParam("min")) {
      limiteMin = request->getParam("min")->value().toInt();
      preferencias.putInt("min", limiteMin); // <--- SALVA NA MEMÓRIA
    }
    if(request->hasParam("max")) {
      limiteMax = request->getParam("max")->value().toInt();
      preferencias.putInt("max", limiteMax); // <--- SALVA NA MEMÓRIA
    }
    request->send(200);
  });

  server.on("/valor", HTTP_GET, [](AsyncWebServerRequest *request){
    long soma = 0;
    for(int i=0; i<15; i++){ soma += analogRead(potPin); delay(1); }
    int v = soma / 15;
    String cor = "verde";
    digitalWrite(ledVerde, LOW); digitalWrite(ledAmarelo, LOW); digitalWrite(ledVermelho, LOW);
    if(v < limiteMin || v > limiteMax) {
      digitalWrite(ledVermelho, HIGH); cor = "vermelho";
    } else if (v > (limiteMax - 150) || v < (limiteMin + 150)) {
      digitalWrite(ledAmarelo, HIGH); cor = "amarelo";
    } else {
      digitalWrite(ledVerde, HIGH);
    }
    request->send(200, "application/json", "{\"val\":" + String(v) + ",\"cor\":\"" + cor + "\"}");
  });

  server.begin();
}

void loop() {}
