#include <ModbusMaster.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <SPI.h>
#include <SD.h>
#include <virtuabotixRTC.h>

// Definir qual pino vai controlar o MAX485
#define PINO_MAX485 2

const int pinoCS = 53;

unsigned long tempoAnterior = 0;
const unsigned long INTERVALO_LEITURA = 5000;

// Inicializa o relógio (Pinos: CLK, DAT, RST)
virtuabotixRTC meuRTC(5, 6, 7);
//define data
String data = "";
//criação dos modbus de contato
ModbusMaster node;                    // ID - 10 -> Uv e Ph (ambos multiplicados por 100 (Ph é o 0, UV é o 1, Amostragem do ph é o 2))
ModbusMaster node2;                   // ID - 20 -> Oxigenio, Condutividade,

// Configuração da resolução do OLED (128x64 pixels)
#define LARGURA_OLED 128
#define ALTURA_OLED 64
// Cria o objeto do display usando o barramento I2C (&Wire)
  Adafruit_SH1106G display = Adafruit_SH1106G(128, 64, &Wire, -1);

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
  //Iniciando serial modbus (Pinos 18 e 19)
  Serial1.begin(9600);
    //Iniciando serial do Lora
  Serial2.begin(9600);
  //---Lora configs---
  // Colocar em modo baixo o pino 17 (precisa de um divisor de tensão para 3.3V)
  pinMode(17, INPUT);
  digitalWrite(17, LOW);



  //Definindo pino de saída para o cartao sd
  pinMode(pinoCS, OUTPUT);
  if (!SD.begin(pinoCS)) {
    Serial.println("ERRO: Cartao nao encontrado.");
    while (1); 
  }
//ajusta o horario
 //meuRTC.setDS1302Time(00, 42, 14, 6, 16, 10, 2026);


  // Configurar o pino como saída e garantir que ele inicie ouvindo (LOW)
  pinMode(PINO_MAX485, OUTPUT);
  digitalWrite(PINO_MAX485, LOW);
  // Nós de transmissão
  node.begin(10, Serial1);
  node.preTransmission(preTransmission);
  node.postTransmission(postTransmission);

  node2.begin(20, Serial1);
  node2.preTransmission(preTransmission);
  node2.postTransmission(postTransmission);

  //Configuração do Led
  display.begin(0x3C,true);
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Iniciando o sistema...");
  display.display();
}

void loop() {
  //Tempo anterior
  unsigned long tempoAtual = millis();
  if (tempoAtual - tempoAnterior >= INTERVALO_LEITURA) {
    // Guarda o tempo desta leitura para contar os próximos 5 segundos
    tempoAnterior = tempoAtual;
    //Limpa o display
    display.clearDisplay();
    display.setCursor(0, 0);
    //Atualiza a data
    meuRTC.updateTime();
    data = String(meuRTC.dayofmonth) + "/" + String(meuRTC.month) + "/" + String(meuRTC.year) + " " + String(meuRTC.hours) + ":" +  String(meuRTC.minutes) + ":" + String(meuRTC.seconds);
    display.println(data);
    // Leitura de todos os modbus
    while (Serial1.available()) { Serial1.read(); } 
    comunicacaoMODBUS(node,10,11);
    comunicacaoMODBUS(node2,20,5);
  }
}

void comunicacaoMODBUS(ModbusMaster &node,int ID,int registradores){
  uint8_t resultado;
  uint8_t error = 0;
  String pacote =data + ";" + "ID:" + String(ID);
  node.clearResponseBuffer();
  //Abre o arquivo
  File arquivo = SD.open("dados.csv", FILE_WRITE);
  
  resultado = node.readHoldingRegisters(0, registradores);
  if (resultado == node.ku8MBSuccess) {
    //Leitura do registradores e então escrita
    display.println("ID:"+ String(ID) + ". Status: Ok");
    for (int i = 0; i < registradores; i++) {
      Serial.print("ID:"+ String(ID) + " - Reg "+ String(i) +": "); // Print na tela dos dados
      Serial.println(node.getResponseBuffer(i));
      pacote +=";" + String(node.getResponseBuffer(i));
    }
    //Envio do pacote de dados via lora
    Serial2.println(pacote);
    //Leitura no cartão SD do pacote de informações
    if (arquivo) {
      Serial.println(pacote);
      arquivo.print(pacote);            
    } 
    else {
      Serial.println("ERRO: Nao foi possivel abrir dados.csv.");
      error = 1;
    }
  } else {
    //Mostra o erro
    pacote += ";ERROR;" + String(resultado,HEX);
    display.print("ID "+ String(ID) +". Error: 0x");
    display.println(resultado, HEX);
    Serial.print("Falha ID "+ String(ID) +". Codigo de erro: 0x");
    arquivo.print(pacote);
    Serial2.println(pacote);
    Serial.println(resultado, HEX);
  }
  if(error == 1){
    display.println("Error:arquivo dados.csv");
  }
  //Pula uma linha e fecha o arquivo
  display.display();
  arquivo.println();
  arquivo.close();   

}