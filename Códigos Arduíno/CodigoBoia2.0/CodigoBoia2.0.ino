#include <ModbusMaster.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <SPI.h>
#include <SD.h>
#include <virtuabotixRTC.h>

// Definir qual pino vai controlar o MAX485
#define PINO_MAX485 2
#define PINO_LORA_M1 9
#define PINO_LORA_M0 8
#define LORA_AUX 3 
const int pinoCS = 53;

const char* NOME_FICHEIRO = "dados.csv";

unsigned long tempoAnterior = 0;
const unsigned long INTERVALO_LEITURA = 5000;

// Inicializa o relógio (Pinos: CLK, DAT, RST)
virtuabotixRTC meuRTC(5, 6, 7);
//define data
String data = "";
volatile bool send_DATA_MODE = false;

//criação dos modbus de contato
ModbusMaster node;                    // ID - 10 -> UV*10,Chuva Acumulada, Chuva Incremento*10, Status_Chuva, Temperatura*100, Umidade*100, Pressao*10, Heading, Velocidade do Vento*10, Direcao do vento, Status do vento
ModbusMaster node2;                   // ID - 20 -> Ordem Temperatura*10, Oxigenio*10 ,Turbidez*10, Condutividade*10, Ph*100 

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

void loraInterrupt() {
  send_DATA_MODE = true;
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

  //configuração dos pinos de controle de estado do Lora
  pinMode(PINO_LORA_M1, OUTPUT);
  pinMode(PINO_LORA_M0, OUTPUT);
  pinMode(LORA_AUX, INPUT_PULLUP);

  //inicia o Lora em estado power-saving
  altera_Estado_Lora(1);

  //Definindo pino de saída para o cartao sd
  pinMode(pinoCS, OUTPUT);
  if (!SD.begin(pinoCS)) {
    Serial.println("ERRO: Cartao nao encontrado.");
    while (1); 
  }

  // Ativa o Gatilho do AUX (FALLING = quando passa de High para Low)
  attachInterrupt(digitalPinToInterrupt(LORA_AUX), loraInterrupt, FALLING);
  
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
  display.begin(0x3C, true);
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Iniciando o sistema...");
  display.display();
  //Define hora -> meuRTC.setDS1302Time(00, 52, 16, 3, 10, 11, 2026);
}

void loop() {
  //Tempo anterior
  unsigned long tempoAtual = millis();
  
  if (tempoAtual - tempoAnterior >= INTERVALO_LEITURA) {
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
    comunicacaoMODBUS(node, 10, 11);
    comunicacaoMODBUS(node2, 20, 5);
  }

  if(send_DATA_MODE == true) {
    send_DATA_MODE = false;
    delay(50);
    
    if(Serial2.available()) {
      //Verifica o que foi recebido
      String pacote = Serial2.readStringUntil('\n');
      pacote.trim();
      
      //Se o que foi recebido é a requisição, muda de estado e envia de volta
      if(pacote == "REQBOIA") {
        Serial.println("\nMudando de estado...");
        altera_Estado_Lora(0);
        
        while(digitalRead(LORA_AUX) == LOW) { } // Aguarda módulo estabilizar
        
        delay(50);
        //AQUI ENVIA TODOS OS DADOS
        send_DATA_LORA();
        altera_Estado_Lora(1);
      }
    }
  }
}

void altera_Estado_Lora(int estado){
    switch(estado){
      case 0: 
      //E32 em modo normal de operação, alto consumo de energia
        digitalWrite(PINO_LORA_M0, LOW);
        digitalWrite(PINO_LORA_M1, LOW);
        break;
    
      case 1:
      //E32 em power-saving, necessita de wake up de outro lora para acordar
        digitalWrite(PINO_LORA_M0, LOW);
        digitalWrite(PINO_LORA_M1, HIGH);
        break;
      default:
        Serial.println("Valor inválido para operação do Lora, escolha entre 0-Normal ou 1-Power-saving");
    }
}

void send_DATA_LORA() {
  File arquivo = SD.open(NOME_FICHEIRO, FILE_READ);
  if (!arquivo) {
    while(digitalRead(LORA_AUX) == LOW) { delay(5); }
    Serial2.println("VAZIO");
    delay(15);
    while(digitalRead(LORA_AUX) == LOW) { delay(5); }
    return;
  }

  Serial.println("A descarregar SD para o receptor...");
  
  while (arquivo.available()) {
    String linha = arquivo.readStringUntil('\n');
    linha.trim();
    if(linha.length() > 0) {
      
      // ===============================================================
      // O FATIADOR DE PACOTES: Evita falhas de CRC pelo ar
      // Corta as linhas longas em blocos seguros de 40 caracteres
      // ===============================================================
      int tamanho = linha.length();
      int posicao = 0;
      
      while (posicao < tamanho) {
        // Pega um pedaço de até 40 letras
        int tamanhoPedaco = min(40, tamanho - posicao);
        String pedaco = linha.substring(posicao, posicao + tamanhoPedaco);
        
        while(digitalRead(LORA_AUX) == LOW) { delay(5); }
        
        // Se for o último pedaço da linha, envia com a quebra (println)
        if (posicao + tamanhoPedaco == tamanho) {
          Serial2.println(pedaco); 
        } else {
          // Se for o começo ou meio, envia sem quebra (print)
          Serial2.print(pedaco); 
        }
        
        delay(15); // Dá o "susto" pro LoRa empacotar e enviar este pedaço
        while(digitalRead(LORA_AUX) == LOW) { delay(5); }
        
        posicao += tamanhoPedaco; // Avança para o próximo pedaço
      }
      // ===============================================================
      
      delay(150); // Uma pausa relaxante entre linhas completas
    }
  }
  
  // Proteção da palavra final
  while(digitalRead(LORA_AUX) == LOW) { delay(5); }
  Serial2.println("FIM_DADOS");
  delay(15);
  while(digitalRead(LORA_AUX) == LOW) { delay(5); }
  
  Serial.println("À espera do OK do receptor");

  // Limpa ruídos ou ecos residuais do ar antes de escutar o OK
  while (Serial2.available()) {
    Serial2.read();
  }

  // Espera pela confirmação
  unsigned long espera = millis();
  String resposta = "";
  while (millis() - espera < 5000) {
    if (Serial2.available()) {
      resposta = Serial2.readStringUntil('\n');
      resposta.trim();
      
      // Busca flexível também no Mega para máxima estabilidade
      if (resposta.indexOf("OK") != -1) {
        break;
      } else if (resposta.length() > 0) {
        Serial.println("Ignorado ruído: " + resposta);
      }
    }
  }

  if (resposta.indexOf("OK") != -1) {
    Serial.println("OK Recebido!");
    meuRTC.updateTime();
    
    char nomeBackup[13];
    sprintf(nomeBackup, "%02d%02d%02d%02d.csv", meuRTC.dayofmonth, meuRTC.month, meuRTC.hours, meuRTC.minutes);
    
    File backup = SD.open(nomeBackup, FILE_WRITE);
    
    // Rebobina o ficheiro original para o início antes de o copiar!
    arquivo.seek(0);
    
    while(arquivo.available()){
      backup.write(arquivo.read());
    }
    
    backup.close();
    arquivo.close();
    SD.remove(NOME_FICHEIRO);
    Serial.println("Backup gerado e memoria limpa!");
    
  } else {
    Serial.println("FALHA DE OK! Os dados mantêm-se no SD.");
    arquivo.close();
  }
}
//Faz todo o controle de comunicação via max485
void comunicacaoMODBUS(ModbusMaster &node, int ID, int registradores){
  uint8_t resultado;
  uint8_t error = 0;
  String pacote = data + ";" + "ID:" + String(ID);
  node.clearResponseBuffer();
  
  //Abre o arquivo
  File arquivo = SD.open(NOME_FICHEIRO, FILE_WRITE);
  
  resultado = node.readHoldingRegisters(0, registradores);
  if (resultado == node.ku8MBSuccess) {
    //Leitura do registradores e então escrita
    display.println("ID:"+ String(ID) + ". Status: Ok");
    for (int i = 0; i < registradores; i++) {
      Serial.print("ID:"+ String(ID) + " - Reg "+ String(i) +": "); // Print na tela dos dados
      Serial.println(node.getResponseBuffer(i));
      pacote += ";" + String(node.getResponseBuffer(i));
    }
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
    
    if(arquivo){ arquivo.print(pacote); }
    
    Serial.println(resultado, HEX);
  }
  
  if(error == 1){
    display.println("Error:arquivo dados.csv");
  }
  
  //Pula uma linha e fecha o arquivo
  display.display();
  if(arquivo) {
    arquivo.println();
    arquivo.close();   
  }
}