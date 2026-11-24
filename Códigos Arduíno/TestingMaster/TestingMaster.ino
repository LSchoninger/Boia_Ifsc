#include <SoftwareSerial.h>

SoftwareSerial rs485(10, 11); // RX, TX
#define PINO_MAX485 2

void setup() {
  Serial.begin(9600);
  rs485.begin(9600);
  pinMode(PINO_MAX485, OUTPUT);
  digitalWrite(PINO_MAX485, LOW); // Inicia ouvindo
  Serial.println("--- INICIANDO TESTE DO MESTRE ---");
}

void loop() {
  Serial.println("Enviando PING...");
  
  // 1. Mestre fala
  digitalWrite(PINO_MAX485, HIGH); 
  rs485.print("PING");
  delay(10); // Pausa minúscula para garantir que a última letra saiu do chip
  digitalWrite(PINO_MAX485, LOW);  // Volta a ouvir

  // 2. Mestre espera a resposta por 1 segundo
  unsigned long inicioEspera = millis();
  String resposta = "";
  
  while(millis() - inicioEspera < 1000) {
    while(rs485.available()) {
      resposta += (char)rs485.read();
      delay(2);
    }
  }

  // 3. Avalia o que aconteceu
  if(resposta.indexOf("PONG") >= 0) {
    Serial.println("✅ SUCESSO: Recebi o PONG! A ida e a volta estao perfeitas.");
  } else {
    Serial.println("❌ ERRO: Fiquei no vacuo... Nenhuma resposta chegou.");
  }
  
  Serial.println("---------------------------------");
  delay(1500); // Espera um pouco antes do próximo teste
}