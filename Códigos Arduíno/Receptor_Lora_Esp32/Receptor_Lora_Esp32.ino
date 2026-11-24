#include <HardwareSerial.h>

// Chama a Serial2 física do ESP32
HardwareSerial loraESP(2); 

// Pinos que vamos usar no ESP32
const int RX_PIN = 16;
const int TX_PIN = 17;

void setup() {
  // A porta do Cabo USB (Note que o ESP32 usa 115200 como padrão no monitor)
  Serial.begin(115200);
  
  // Inicia a porta do LoRa: Baud rate, Formato Padrão, Pino RX, Pino TX
  loraESP.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN);
  
  Serial.println("ESP32 BASE STATION: Iniciado com sucesso!");
}

void loop() {
  if (loraESP.available()) {
    
    String recebido = loraESP.readStringUntil('\n');
    recebido.trim();
    
    if (recebido.length() > 0) {
      Serial.println(recebido);
    }
  }
}