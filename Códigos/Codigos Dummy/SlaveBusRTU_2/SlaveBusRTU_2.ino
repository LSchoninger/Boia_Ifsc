#include <SoftwareSerial.h>
#include <ModbusRTUSlave.h>

const byte rxPin = 10;
const byte txPin = 11;
SoftwareSerial modbusSerial(rxPin, txPin);

//Criar uma variável indicando o pino do DE/RE
const byte pinoControleMAX485 = 2;

// Instanciar o slave
ModbusRTUSlave modbus(modbusSerial, pinoControleMAX485); 

uint16_t holdingRegisters[2];

void setup() {
  modbusSerial.begin(9600);
  modbus.configureHoldingRegisters(holdingRegisters, 2);
  modbus.begin(2, 9600);
  
  // A própria biblioteca configura o pino 2 como saída quando inicia.
}

void loop() {
  // Leitura de dados
  holdingRegisters[0] = 20; 
  holdingRegisters[1] = millis() / 10000; 

  modbus.poll();
}