#include <WiFi.h>
#include <base64.h>

// O protocolo NTRIP v1 funciona sobre uma requisição HTTP GET contínua. 
// O código abaixo conecta ao caster do IBGE, envia sua posição aproximada 
// (sentença NMEA GGA, exigida por alguns casters para validar a linha de base) 
// e encaminha o fluxo binário RTCM direto para a UART2.

// Configurações de Rede
const char* ssid = "SUA_REDE_WIFI";
const char* password = "SUA_SENHA_WIFI";

// Configurações RBMC-IP (IBGE)
const char* ntripHost = "170.84.40.52";
const int ntripPort = 2101;
const char* mountpoint = "POLI0"; // Substitua pela estação mais próxima -https://geoftp.ibge.gov.br/informacoes_sobre_posicionamento_geodesico/rbmc/cartogramas/RBMC_2024.pdf
const char* ntripUser = "SEU_USUARIO_IBGE";
const char* ntripPass = "SUA_SENHA_IBGE";

// Pinos UART para o módulo GNSS RTK
#define GNSS_RX 16
#define GNSS_TX 17

WiFiClient client;
unsigned long lastGgaTime = 0;

void setup() {
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, GNSS_RX, GNSS_TX);

  WiFi.begin(ssid, password);
  Serial.print("Conectando ao Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi conectado!");

  connectNtrip();
}

void connectNtrip() {
  Serial.println("Conectando ao caster do IBGE...");
  if (!client.connect(ntripHost, ntripPort)) {
    Serial.println("Falha na conexão TCP com o IBGE.");
    return;
  }

  // Codifica usuario:senha em Base64
  String auth = String(ntripUser) + ":" + String(ntripPass);
  String authBase64 = base64::encode(auth);

  // Monta o cabeçalho HTTP NTRIP v1
  String request = "GET /" + String(mountpoint) + " HTTP/1.0\r\n";
  request += "User-Agent: NTRIP ESP32Client/1.0\r\n";
  request += "Authorization: Basic " + authBase64 + "\r\n";
  request += "Connection: close\r\n\r\n";

  client.print(request);

  // Aguarda resposta do servidor (espera "ICY 200 OK")
  unsigned long timeout = millis();
  while (client.available() == 0) {
    if (millis() - timeout > 5000) {
      Serial.println("Timeout aguardando resposta do IBGE.");
      client.stop();
      return;
    }
  }

  while (client.available()) {
    String line = client.readStringUntil('\n');
    Serial.println(line);
    if (line.indexOf("200 OK") >= 0) {
      Serial.println("Autenticado! Recebendo correções RTCM...");
      break;
    }
  }
}

void loop() {
  // Reconecta caso a conexão caia
  if (!client.connected()) {
    Serial.println("Desconectado do IBGE. Tentando reconectar em 5s...");
    delay(5000);
    connectNtrip();
    return;
  }

  // 1. Lê bytes RTCM do IBGE e envia para o módulo GNSS
  while (client.available()) {
    uint8_t rtcmByte = client.read();
    Serial2.write(rtcmByte);
  }

  // 2. Lê dados do módulo GNSS e repassa sentença $GPGGA / $GNGGA ao IBGE a cada 10s
  if (Serial2.available()) {
    String nmea = Serial2.readStringUntil('\n');
    if (nmea.startsWith("$GPGGA") || nmea.startsWith("$GNGGA")) {
      if (millis() - lastGgaTime > 10000) {
        client.println(nmea);
        lastGgaTime = millis();
      }
      // Imprime no monitor serial para acompanhar o status do Fix (campo 6: 4=RTK Fixed, 5=Float)
      Serial.println(nmea);
    }
  }
}
