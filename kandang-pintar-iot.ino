#include <WiFiManager.h>
#include <Wire.h>
#include <ESP8266HTTPClient.h>
#include <ArduinoJson.h>
#include <BH1750.h>
#include "DHT.h"

#define DHT_TYPE DHT11
#define DHT_PIN  D1
#define RELAY_1 D5
#define RELAY_2 D6
const char* serverUrl = "http://192.168.1.7/kandang-pintar/api/insert-suhu/";
const char* lampuUrl = "http://192.168.1.7/kandang-pintar/api/lampu";

DHT dht(DHT_PIN, DHT_TYPE);
BH1750 lightMeter;

void setup() {
  Serial.begin(9600);
  delay(1500);

  pinMode(RELAY_1, OUTPUT);
  pinMode(RELAY_2, OUTPUT);
  digitalWrite(RELAY_1, HIGH);
  digitalWrite(RELAY_2, HIGH);
  dht.begin();
  Wire.begin(D3, D2);   // SDA = D3, SCL = D2
  lightMeter.begin();

  WiFiManager wm;
  wm.setCustomHeadElement(R"(
  <script>
    // Redirect otomatis ke /wifi
    if(window.location.pathname === "/" || window.location.pathname === "/index") {
      window.location.href = "/wifi";
    }

    // Setelah wifi berhasil disimpan (halaman success)
    document.addEventListener("DOMContentLoaded", function () {
      const bodyText = document.body.textContent || "";
      if (bodyText.includes("Credentials Saved") || bodyText.includes("Konfigurasi Disimpan")) {
        // Ganti ke URL dashboard kamu
        window.location.href = "http://192.168.1.7/kandang-pintar/dashboard";
      }
    });
  </script>
  <style>
    @import url('https://fonts.googleapis.com/css2?family=Poppins:wght@400;600&display=swap');

    /* BODY & HALAMAN */
    body {
      background: linear-gradient(180deg, #0d1117, #1b1f25) !important;
      color: #d3d8e0 !important;
      font-family: 'Poppins', sans-serif !important;
      text-align: center !important;
      margin: 0 !important;
      padding: 20px !important; /* padding kiri-kanan mobile */
    }

    /* HEADER CUSTOM */
    .msg {
      margin: 20px auto 30px auto;
      max-width: 400px;
      background: #161b22 !important;
      border-radius: 12px;
      padding: 20px;
      box-shadow: 0 0 15px rgba(0,0,0,0.3);
      text-align: center;
    }

    h1 { color: #6cb4ff !important; margin-bottom: 10px; }
    p { color: #aeb6c1 !important; font-size: 14px; line-height: 1.6; }

    /* TABLE FORM WI-FI */
    table {
      width: 100% !important;
      border-collapse: separate;
      border-spacing: 0 12px !important;
      margin: 10px 0 !important;
    }
    td {
      padding: 0 10px !important;
    }

    /* Target input password khusus WiFiManager */
    input[type=password], input.form-control[type=password] {
        background-color: #21262d !important; /* gelap */
        color: #f5f5f5 !important;            /* teks terang */
        width: 100% !important;
        box-sizing: border-box !important;
        padding: 10px !important;
        border-radius: 8px !important;
        border: none !important;
        font-size: 14px !important;
    }

    input:-webkit-autofill {
      -webkit-text-fill-color: #f5f5f5 !important;
      -webkit-box-shadow: 0 0 0px 1000px #21262d inset !important;
    }

    input[type=checkbox] {
      accent-color: #6cb4ff; /* warna checkbox show password */
    }

    /* BUTTON SAVE */
    button {
      width: 100% !important;
      padding: 12px !important;
      border-radius: 8px !important;
      background-color: #2d74da !important;
      color: #fff !important;
      font-weight: 600 !important;
      border: none !important;
      cursor: pointer !important;
      font-size: 14px;
      transition: 0.3s;
    }

    button:hover { 
      background-color: #3c82e6 !important;
      transform: translateY(-1px);
      box-shadow: 0 2px 6px rgba(108,180,255,0.2);
    }

    /* LINKS */
    a { color: #6cb4ff !important; text-decoration: none; }
    a:hover { text-decoration: underline !important; }

    /* RESPONSIVE MOBILE */
    @media (max-width: 480px) {
      .msg { padding: 15px; }
      h1 { font-size: 20px; }
      p { font-size: 13px; }
      input[type=text], input[type=password] { font-size: 13px; }
      button { font-size: 13px; padding: 10px; }
    }
  </style>

  <!-- HEADER CUSTOM -->
  <div class='msg'>
    <h1>🐔 KandangCerdas</h1>
    <p>Silakan pilih jaringan WiFi untuk sistem monitoring kandang ayam Anda.</p>
  </div>
  )");

  wm.resetSettings();
  bool res;
  res = wm.startConfigPortal("KandangCerdas_AP","");

  if(!res) {
    Serial.println("Failed to connect");
  } 
  else {
    Serial.println("connected...yeey :)");
  }
}



void loop() {
  float temperature = dht.readTemperature();

  if (isnan(temperature)) { 
    Serial.println("Gagal membaca data dari DHT11!");
    return;
  }

  // ---------- BACA CAHAYA ----------
  float lux = lightMeter.readLightLevel();
  Serial.print("Cahaya: ");
  Serial.print(lux);
  Serial.println(" lux");

  String url = String(serverUrl) + temperature;

  // ====================== SUHU =======================
  if (temperature > 27){
    digitalWrite(RELAY_2, LOW);
  }else {
    digitalWrite(RELAY_2, HIGH);
  }
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    WiFiClient client;

    http.begin(client, url);
    http.addHeader("Content-Type", "application/json");

    int httpCode = http.POST("");

    Serial.print("Kirim suhu: ");
    Serial.println(temperature);

    Serial.print("Response code: ");
    Serial.println(httpCode);

    if (httpCode > 0) {
      String payload = http.getString();
      Serial.println("Response:");
      Serial.println(payload);
    }

    http.end();
  }

  // ------------------ GET STATUS LAMPU DARI DASHBOARD ------------------
  int remoteLampu = -1; // -1 = tidak ada perintah dashboard

  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    WiFiClient client;

    http.begin(client, lampuUrl);
    int httpCode = http.GET();

    if (httpCode > 0) {
      String payload = http.getString();

      StaticJsonDocument<200> doc;
      if (deserializeJson(doc, payload) == DeserializationError::Ok) {
        remoteLampu = doc["data"].as<String>().toInt(); // "1" -> 1
      }
    }

    http.end();
  }

  // ------------------ KONTROL LAMPU ------------------
  int finalLampuStatus;
  // MODE AUTOMATIS BERDASARKAN SENSOR LUX
  if (lux < 10) {
    finalLampuStatus = 1;   // lampu ON
  } 
  else {
    // MODE MANUAL: mengikuti dashboard
    if (remoteLampu != -1) {
      finalLampuStatus = remoteLampu;  
    } else {
      finalLampuStatus = 0; // default OFF kalau API error
    }
  }
  // Terapkan ke relay (active low)
  digitalWrite(RELAY_1, finalLampuStatus == 1 ? LOW : HIGH);

  delay(5000);
}
