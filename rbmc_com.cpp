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
// IMPORTANTE: Use mountpoint terminado em "1" (ex: POLI1) para receber mensagens MSM necessárias ao LC29HEA
const char* ntripHost = "170.84.40.52";
const int ntripPort = 2101;
const char* mountpoint = "POLI1"; 
const char* ntripUser = "SEU_USUARIO_IBGE";
const char* ntripPass = "SUA_SENHA_IBGE";

// Pinos UART1 do LC29HEA conectados ao ESP32
#define GNSS_RX 16 // Conectar ao TXD (UART1) do LC29HEA
#define GNSS_TX 17 // Conectar ao RXD (UART1) do LC29HEA

// Baud rate padrão do LC29HEA é 460800 (altere para 115200 se sua placa usar essa taxa)
#define GNSS_BAUD 460800 

WiFiClient client;
unsigned long lastGgaTime = 0;
String nmeaBuffer = "";
uint8_t rtcmBuffer[512];

void configureLC29HEA() {
  // Garante que o módulo está em modo Rover (1) e não Base (2)
  Serial2.println("$PQTMCFGRCVRMODE,W,1*2A");
  delay(100);
  // Reduz a taxa de saída NMEA de 10Hz para 1Hz (1000ms) para evitar gargalo na serial do ESP32
  Serial2.println("$PAIR050,1000*12");
  delay(100);
}

void connectNtrip() {
  Serial.println("Conectando ao caster RBMC-IP do IBGE...");
  if (!client.connect(ntripHost, ntripPort)) {
    Serial.println("Falha na conexão TCP com o IBGE.");
    return;
  }

  String auth = String(ntripUser) + ":" + String(ntripPass);
  String authBase64 = base64::encode(auth);

  String request = "GET /" + String(mountpoint) + " HTTP/1.0\r\n";
  request += "User-Agent: NTRIP ESP32_LC29HEA/1.0\r\n";
  request += "Authorization: Basic " + authBase64 + "\r\n";
  request += "Connection: close\r\n\r\n";

  client.print(request);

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
    if (line.indexOf("200 OK") >= 0) {
      Serial.println("Conectado! Transmitindo RTCM3 (MSM) para o LC29HEA...");
      break;
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial2.setRxBufferSize(2048); // Aumenta buffer serial para suportar rajadas NMEA/RTCM
  Serial2.begin(GNSS_BAUD, SERIAL_8N1, GNSS_RX, GNSS_TX);

  delay(500);
  configureLC29HEA();

  WiFi.begin(ssid, password);
  Serial.print("Conectando ao Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi conectado!");

  connectNtrip();
}

void loop() {
  if (!client.connected()) {
    Serial.println("Conexão NTRIP perdida. Reconectando em 5s...");
    delay(5000);
    connectNtrip();
    return;
  }

  // 1. Transferência em bloco (não-bloqueante) do RTCM do IBGE para a UART1 do LC29HEA
  int availableBytes = client.available();
  if (availableBytes > 0) {
    int bytesToRead = min(availableBytes, (int)sizeof(rtcmBuffer));
    int bytesRead = client.read(rtcmBuffer, bytesToRead);
    if (bytesRead > 0) {
      Serial2.write(rtcmBuffer, bytesRead);
    }
  }

  // 2. Leitura caractere a caractere das sentenças NMEA vindas do LC29HEA
  while (Serial2.available()) {
    char c = Serial2.read();
    if (c == '\n') {
      nmeaBuffer.trim();
      if (nmeaBuffer.startsWith("$GNGGA") || nmeaBuffer.startsWith("$GPGGA")) {
        // Envia GGA ao caster a cada 10 segundos (necessário para redes VRS/NTRIP)
        if (millis() - lastGgaTime > 10000) {
          client.println(nmeaBuffer);
          lastGgaTime = millis();
        }
        Serial.println(nmeaBuffer);
      }
      nmeaBuffer = "";
    } else if (c != '\r') {
      nmeaBuffer += c;
    }
  }
}
