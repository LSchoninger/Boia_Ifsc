#include <ModbusMaster.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// Definir qual pino vai controlar o MAX485
#define PINO_MAX485 2

ModbusMaster node;                    // ID - 10 
ModbusMaster node2;                   // ID - 20 -
ModbusMaster node3;                   // ID - 30 -> Pluviometro 
ModbusMaster node4; 

// Configuração da resolução do OLED (128x64 pixels)
#define LARGURA_OLED 128
#define ALTURA_OLED 64
// Cria o objeto do display usando o barramento I2C (&Wire)
//Adafruit_SH1106G display = Adafruit_SH1106G(128, 64, &Wire, -1);

// Executada automaticamente ANTES de enviar o pacote
void preTransmission() {
  digitalWrite(PINO_MAX485, HIGH);  // "Aperta o botão" do rádio (Modo Transmissão)
}

// Executada automaticamente APÓS enviar o pacote
void postTransmission() {
  digitalWrite(PINO_MAX485, LOW);
}

void setup() {
  Serial.begin(9600);
  
  // INICIANDO A PORTA FÍSICA DO MEGA (Pinos 18 e 19)
  Serial1.begin(9600);

  // Configurar o pino como saída e garantir que ele inicie ouvindo (LOW)
  pinMode(PINO_MAX485, OUTPUT);
  digitalWrite(PINO_MAX485, LOW);

  // Atrelando os nós à Serial1 nativa
  node.begin(10, Serial1);
  node.preTransmission(preTransmission);
  node.postTransmission(postTransmission);

  node2.begin(20, Serial1);
  node2.preTransmission(preTransmission);
  node2.postTransmission(postTransmission);

  node3.begin(30, Serial1);
  node3.preTransmission(preTransmission);
  node3.postTransmission(postTransmission);

  node4.begin(40, Serial1);
  node4.preTransmission(preTransmission);
  node4.postTransmission(postTransmission);

// if(!display.begin(0x3C, true)) {
//     Serial.println("Falha ao iniciar o OLED");
//     for(;;); 
// //   }
//   display.clearDisplay();      // Apaga a memória visual
//   display.setTextSize(1);      // Tamanho da fonte
//   display.setTextColor(SH110X_WHITE); // Cor (branca)
  
//   display.setCursor(0, 10);    // Coluna 0, Linha 10 (pixels)
//   display.println(F("Sistema Monitoramento da Boia"));
//   display.setCursor(0, 25);
//   display.println(F("Iniciando..."));
  
//   display.display();           // enviar o desenho pra tela
//   delay(2000);
}

void loop() {
  uint8_t resultado;
  //display.clearDisplay();
  //display.setCursor(0, 0);
  // LEITURA DO ESCRAVO 10
  while (Serial1.available()) { Serial1.read(); } 
  node.clearResponseBuffer();
  resultado = node.readHoldingRegisters(0, 3);

  if (resultado == node.ku8MBSuccess) {
    int valorReg1 = node.getResponseBuffer(0); 
    int valorReg2 = node.getResponseBuffer(1);
    int valorReg3 = node.getResponseBuffer(1);
    Serial.print("ID:10 - Reg 0: ");
    Serial.println(node.getResponseBuffer(0));
    Serial.print("ID:10 - Reg 1: ");
    Serial.println(node.getResponseBuffer(1));
    Serial.print("ID:10 - Reg 2: ");
    Serial.println(node.getResponseBuffer(2));

    // display.setTextSize(1);
    // display.print(F("ID 10 - Status: Ok - "));
    // display.print(F("Reg 1: ")); display.println(valorReg1);
    // display.print(F("- Reg 2: ")); display.println(valorReg2);
    // display.print(F("- Reg 3: ")); display.println(valorReg3);
  } else {
    // Se a rede Modbus falhar, avisa na tela
  // display.setTextSize(1);
  //   display.print(F("ID - 10 - Status:0x"));
  //   display.println(resultado, HEX);
    Serial.print("Falha ID 10. Codigo de erro: 0x");
    Serial.println(resultado, HEX);
  }
 // display.display(); 

  delay(1000); //

  // LEITURA DO ESCRAVO 20
  while (Serial1.available()) { Serial1.read(); } 

  resultado = node2.readHoldingRegisters(0,4);
  if (resultado == node2.ku8MBSuccess) {
    // int valorReg1 = node.getResponseBuffer(0); 
    // int valorReg2 = node.getResponseBuffer(1);
    // int valorReg3 = node.getResponseBuffer(1);
    //multiplicados por 100 todos.
    Serial.print("ID:20 - Reg 0: ");
    Serial.println(node2.getResponseBuffer(0)); 
    Serial.print("ID:20 - Reg 1: ");
    Serial.println(node2.getResponseBuffer(1));
    Serial.print("ID:20 - Reg 2: ");
    Serial.println(node2.getResponseBuffer(2));
    Serial.print("ID:20 - Reg 3: ");
    Serial.println(node2.getResponseBuffer(3));    
    // display.setTextSize(1);
    // display.println(F("ID - 20 - Status: Ok "));
    // display.print(F("Reg 1: ")); display.println(valorReg1);
    // display.print(F("- Reg 2: ")); display.println(valorReg2);
    // display.print(F("- Reg 3: ")); display.println(valorReg3);

  } else {
        // Se a rede Modbus falhar, avisa na tela
    // display.setTextSize(1);
    // display.print(F("ID - 20 - Status:0x"));
    // display.println(resultado, HEX);
     Serial.print("Falha ID 20. Codigo de erro: 0x");
     Serial.println(resultado, HEX);
  }
 // display.display(); 
  delay(1000);

//   // LEITURA DO ESCRAVO 30 (Pluviômetro)
  while (Serial1.available()) { Serial1.read(); } 

  resultado = node3.readHoldingRegisters(0, 6);

  if (resultado == node3.ku8MBSuccess) {
    node.clearResponseBuffer();
    Serial.print("ID:30 - Reg 0: "); // incremento do ultimo ciclo
    Serial.println(node3.getResponseBuffer(0));

    Serial.print("ID:30 - Reg 1: "); // detecção de chuva
    Serial.println(node3.getResponseBuffer(1));

    Serial.print("ID:30 - Reg 2: "); // detecção de chuva
    Serial.println(node3.getResponseBuffer(2));

    Serial.print("ID:30 - Reg 3: "); // Temperatura
    Serial.println(node3.getResponseBuffer(3));    


    Serial.print("ID:30 - Reg 4: "); //umidade
    Serial.println(node3.getResponseBuffer(4));    


    Serial.print("ID:30 - Reg 5: "); //pressão   
    Serial.println(node3.getResponseBuffer(5));    
 
    // display.setTextSize(1);
    // display.println(F("ID - 30 - Status: Ok "));
    // display.print(F("Reg 1: ")); display.println(valorReg1);
    // display.print(F("- Reg 2: ")); display.println(valorReg2);
    // display.print(F("- Reg 3: ")); display.println(valorReg3);

  } else {
    Serial.print("Falha ID 30. Codigo de erro: 0x");
    Serial.println(resultado, HEX);
    // display.setTextSize(1);
    // display.print(F("ID - 30 - Status:0x"));
    // display.println(resultado, HEX);
  }
 // display.display(); 
  delay(1000); 
   while (Serial1.available()) { Serial1.read(); } 

  resultado = node4.readHoldingRegisters(0, 3);

  if (resultado == node4.ku8MBSuccess) {
    node.clearResponseBuffer();
    Serial.print("ID:40 - Reg 0: "); // Bussola
    Serial.println(node4.getResponseBuffer(0));
    Serial.print("ID:40 - Reg 1: "); // Velocidade do vento
    Serial.println(node4.getResponseBuffer(1));
    Serial.print("ID:40 - Reg 2: "); // direção
    Serial.println(node4.getResponseBuffer(2));
    // display.setTextSize(1);
    // display.println(F("ID - 30 - Status: Ok "));
    // display.print(F("Reg 1: ")); display.println(valorReg1);
    // display.print(F("- Reg 2: ")); display.println(valorReg2);
    // display.print(F("- Reg 3: ")); display.println(valorReg3);

  } else {
    Serial.print("Falha ID 40. Codigo de erro: 0x");
    Serial.println(resultado, HEX);
    // display.setTextSize(1);
    // display.print(F("ID - 30 - Status:0x"));
    // display.println(resultado, HEX);
  }
  delay(1000); 
}