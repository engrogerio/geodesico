
#include <WiFi.h>
#include <base64.h>
#include "BluetoothSerial.h"


// O protocolo NTRIP v1 funciona sobre uma requisição HTTP GET contínua. 
// O código abaixo conecta ao caster do IBGE, envia sua posição aproximada 
// (sentença NMEA GGA, exigida por alguns casters para validar a linha de base) 
// e encaminha o fluxo binário RTCM direto para a UART2.

// Configurações do Roteador Wi-Fi do Celular
const char* ssid = "NOME_DO_SEU_ROTEADOR";
const char* password = "SENHA_DO_ROTEADOR";

// Configurações RBMC-IP (IBGE) - Use mountpoint terminado em "1" (ex: SPOR1, POLI1)
const char* ntripHost = "170.84.40.52";
const int ntripPort = 2101;
const char* mountpoint = "POLI1";
const char* ntripUser = "SEU_USUARIO_IBGE";
const char* ntripPass = "SUA_SENHA_IBGE";

// Nome do dispositivo Bluetooth que aparecerá no celular
const char* btDeviceName = "Rover_RTK_LC29HEA";

// Pinos UART1 do LC29HEA conectados ao ESP32
#define GNSS_RX 16 // Conectar ao TXD (UART1) do LC29HEA
#define GNSS_TX 17 // Conectar ao RXD (UART1) do LC29HEA
#define GNSS_BAUD 460800 // Altere para 115200 se sua placa breakout usar essa taxa

WiFiClient client;
BluetoothSerial SerialBT;

unsigned long lastGgaTime = 0;
String nmeaBuffer = "";
uint8_t rtcmBuffer[512];

void configureLC29HEA() {
  // Garante modo Rover (1) e ajusta saída NMEA para 1Hz (ideal para Bluetooth/SW Maps)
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
  request += "User-Agent: NTRIP ESP32_LC29HEA_BT/1.0\r\n";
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
      Serial.println("Conectado! Recebendo RTCM3 do IBGE...");
      break;
    }
  }
}

void setup() {
  Serial.begin(115200);
  
  // Inicia o Bluetooth Classic SPP
  SerialBT.begin(btDeviceName);
  Serial.println("Bluetooth iniciado: " + String(btDeviceName));

  // Inicia UART2 com buffer ampliado para o LC29HEA
  Serial2.setRxBufferSize(2048);
  Serial2.begin(GNSS_BAUD, SERIAL_8N1, GNSS_RX, GNSS_TX);
  delay(500);
  configureLC29HEA();

  // Conecta ao Wi-Fi roteado pelo celular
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
  // Reconexão automática ao IBGE se o sinal 4G oscilar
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

  // 2. Lê sentenças NMEA do LC29HEA e envia para o SW Maps via Bluetooth
  while (Serial2.available()) {
    char c = Serial2.read();
    
    // Repassa imediatamente cada byte NMEA para o aplicativo SW Maps
    if (SerialBT.hasClient()) {
      SerialBT.write(c);
    }

    // Monta a linha localmente apenas para enviar GGA ao IBGE a cada 10s
    if (c == '\n') {
      nmeaBuffer.trim();
      if (nmeaBuffer.startsWith("$GNGGA") || nmeaBuffer.startsWith("$GPGGA")) {
        if (millis() - lastGgaTime > 10000) {
          client.println(nmeaBuffer);
          lastGgaTime = millis();
        }
        Serial.println(nmeaBuffer); // Log no monitor serial USB
      }
      nmeaBuffer = "";
    } else if (c != '\r') {
      nmeaBuffer += c;
    }
  }
}
