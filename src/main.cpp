#include <Arduino.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>
#include <WidgetRTC.h>

// IMPORTANTE: Este arquivo contém seu Token e Senha do Wi-Fi. 
// Ele NÃO será enviado ao GitHub graças ao seu .gitignore
#include "secrets.h" 

// Definição dos Pinos (Baseado nos seus componentes)
#define PIN_RELE 26          // Pino do Módulo Relé (Bomba)
#define PIN_SOLO 34          // Pino do Sensor de Umidade de Solo
#define PIN_DHT 27           // Pino do Sensor DHT11
#define DHTTYPE DHT11        

DHT dht(PIN_DHT, DHTTYPE);
BlynkTimer timer;
WidgetRTC rtc;

bool regando = false;
const int LIMITE_SECO = 40; // Ajuste conforme a necessidade da sua planta

// Função para registrar a data e hora da rega no Blynk
void registrarRega() {
  String dataHora = String(day()) + "/" + month() + "/" + year() + " às " + hour() + ":" + minute();
  String logMensagem = "Última Rega: " + dataHora;
  
  Blynk.virtualWrite(V5, logMensagem); 
  Serial.println(logMensagem);
}

// Lógica de monitoramento e automação
void monitorarHorta() {
  int leituraSolo = analogRead(PIN_SOLO);
  // Converte a leitura analógica do ESP32 para porcentagem
  int umidadeSolo = map(leituraSolo, 4095, 1500, 0, 100); 
  umidadeSolo = constrain(umidadeSolo, 0, 100);
  
  Blynk.virtualWrite(V1, umidadeSolo);

  // Se o solo estiver seco, liga a bomba. Se estiver úmido, desliga.
  if (umidadeSolo < LIMITE_SECO && !regando) {
    digitalWrite(PIN_RELE, HIGH); 
    regando = true;
    registrarRega(); 
  } 
  else if (umidadeSolo >= (LIMITE_SECO + 15) && regando) {
    digitalWrite(PIN_RELE, LOW); 
    regando = false;
  }
}

void lerSensoresClima() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (!isnan(h) && !isnan(t)) {
    Blynk.virtualWrite(V2, t);
    Blynk.virtualWrite(V3, h);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_RELE, OUTPUT);
  digitalWrite(PIN_RELE, LOW); 

  dht.begin();

  // As variáveis BLYNK_AUTH_TOKEN, ssid e pass estão dentro do seu secrets.h
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  
  rtc.begin(); 

  // Configura os intervalos de leitura
  timer.setInterval(5000L, monitorarHorta);  
  timer.setInterval(10000L, lerSensoresClima); 
}

void loop() {
  Blynk.run();
  timer.run();
}