#include <SoftwareSerial.h>

SoftwareSerial rs485(10, 11); // RX, TX
#define PINO_MAX485 2

void setup() {
  Serial.begin(9600);
  rs485.begin(9600);
  pinMode(PINO_MAX485, OUTPUT);
  digitalWrite(PINO_MAX485, LOW); // Inicia ouvindo
  Serial.println("--- ESCRAVO PRONTO PARA OUVIR ---");
}

void loop() {
  String mensagem = "";
  
  // Se chegar energia pelos fios A e B...
  while(rs485.available()) {
    mensagem += (char)rs485.read();
    delay(2); 
  }

  // Verifica se a energia que chegou formou a palavra PING
  if(mensagem.indexOf("PING") >= 0) {
    Serial.println("✅ Recebi o PING do Mestre! Devolvendo PONG...");
    
    // Responde ao mestre
    digitalWrite(PINO_MAX485, HIGH);
    rs485.print("PONG");
    delay(50); // Garante que terminou de enviar
    digitalWrite(PINO_MAX485, LOW);
  }
}