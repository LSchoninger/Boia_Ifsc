#include <SoftwareSerial.h>

// RX no pino 10, TX no pino 11
SoftwareSerial loraUno(10, 11); 

void setup() {
  Serial.begin(9600);
  loraUno.begin(9600);
  Serial.println("UNO Iniciado: De ouvidos abertos aguardando o Mega...");
  Serial.println("---------------------------------------------------");
}

void loop() {
  // Se o Uno ouvir o Mega...
  if (loraUno.available()) {
    
    // Lê até ao fim da linha
    String recebido = loraUno.readStringUntil('\n');
    recebido.trim(); // Limpa lixo invisível
    
    if (recebido.length() > 0) {
      Serial.print("MENSAGEM RECEBIDA: ");
      Serial.println(recebido);
    }
  }
}