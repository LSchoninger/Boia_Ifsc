#include <ModbusMaster.h>

// Definir qual pino vai controlar o MAX485
#define PINO_MAX485 2

ModbusMaster node10;                  // ID - 10 
ModbusMaster node20;                  // ID - 20 
ModbusMaster node30;                  // ID - 30 (Pluviômetro) 

// Executada automaticamente ANTES de enviar o pacote
void preTransmission() {
  digitalWrite(PINO_MAX485, HIGH);  // Modo Transmissão
}

// Executada automaticamente APÓS enviar o pacote
void postTransmission() {
  digitalWrite(PINO_MAX485, LOW);   // Modo Recepção
}

void setup() {
  Serial.begin(9600);
  
  // INICIANDO A PORTA FÍSICA DO MEGA (Pinos 18 e 19)
  Serial1.begin(9600);
''
  // Configurar o pino como saída e garantir que ele inicie ouvindo (LOW)
  pinMode(PINO_MAX485, OUTPUT);
  digitalWrite(PINO_MAX485, LOW);

  // Atrelando os nós à Serial1 nativa
  node10.begin(10, Serial1);
  node10.preTransmission(preTransmission);
  node10.postTransmission(postTransmission);

  node20.begin(20, Serial1);
  node20.preTransmission(preTransmission);
  node20.postTransmission(postTransmission);

  node30.begin(30, Serial1);
  node30.preTransmission(preTransmission);
  node30.postTransmission(postTransmission);
  
  Serial.println("=================================");
  Serial.println("  MESTRE MODBUS MEGA INICIADO    ");
  Serial.println("=================================");
}

void loop() {
  uint8_t resultado;

  // ==========================================
  // LEITURA DO ESCRAVO 10
  // ==========================================
  // Limpa o buffer para evitar o Erro E0
  while (Serial1.available()) { Serial1.read(); } 
  
  resultado = node10.readHoldingRegisters(0, 2);

  if (resultado == node10.ku8MBSuccess) {
    Serial.print("ID:10 - Reg 0 (Vento): ");
    Serial.println(node10.getResponseBuffer(0));
    Serial.print("ID:10 - Reg 1 (Temp): ");
    Serial.println(node10.getResponseBuffer(1));
  } else {
    Serial.print("Falha ID 10. Codigo de erro: 0x");
    Serial.println(resultado, HEX);
  }
  delay(100); 

  // ==========================================
  // LEITURA DO ESCRAVO 20
  // ==========================================
  while (Serial1.available()) { Serial1.read(); } 

  resultado = node20.readHoldingRegisters(0, 2);

  if (resultado == node20.ku8MBSuccess) {
    Serial.print("ID:20 - Reg 0: ");
    Serial.println(node20.getResponseBuffer(0));
    Serial.print("ID:20 - Reg 1: ");
    Serial.println(node20.getResponseBuffer(1));
  } else {
    Serial.print("Falha ID 20. Codigo de erro: 0x");
    Serial.println(resultado, HEX);
  }
  delay(100);

  // ==========================================
  // LEITURA DO ESCRAVO 30 (Pluviômetro)
  // ==========================================
  while (Serial1.available()) { Serial1.read(); } 

  resultado = node30.readHoldingRegisters(0, 3);

  if (resultado == node30.ku8MBSuccess) {
    Serial.print("ID:30 - Reg 0 (Chuva Acumulada): "); 
    Serial.println(node30.getResponseBuffer(0));
    Serial.print("ID:30 - Reg 1 (Incremento): "); 
    Serial.println(node30.getResponseBuffer(1));
    Serial.print("ID:30 - Reg 2 (Deteccao): "); 
    Serial.println(node30.getResponseBuffer(2));
  } else {
    Serial.print("Falha ID 30. Codigo de erro: 0x");
    Serial.println(resultado, HEX);
  }
  
  Serial.println("---------------------------------");
  delay(2000); 
}