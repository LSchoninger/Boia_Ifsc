#include <HardwareSerial.h>
#include <SD.h>

HardwareSerial loraESP(2); 

#define LORA_M0  4
#define LORA_M1  21
#define LORA_RX  16 
#define LORA_TX  17 

#define PINO_CS_SD 5

const char* NOME_FICHEIRO_ESP = "/boia.csv"; 

bool receiving_Data = false;
unsigned long tempoUltimoPedido = 0;
const unsigned long INTERVALO_PEDIDO = 8000; 

unsigned long tempoUltimoDado = 0;
String bufferLinha = "";

void setup() {
  Serial.begin(115200);
  
  loraESP.setRxBufferSize(1024); 
  loraESP.begin(9600, SERIAL_8N1, LORA_RX, LORA_TX);

  pinMode(LORA_M0, OUTPUT);
  pinMode(LORA_M1, OUTPUT);
  digitalWrite(LORA_M0, HIGH);
  digitalWrite(LORA_M1, LOW);
  delay(100);

  if (!SD.begin(PINO_CS_SD)) {
    Serial.println("Error: Cartao SD nao encontrado");
  } else {
    Serial.println("Cartao SD iniciado com sucesso.");
  }
}

void loop() {
  unsigned long tempoAtual = millis();
  
  if (receiving_Data == false && (tempoAtual - tempoUltimoPedido >= INTERVALO_PEDIDO)) {
    tempoUltimoPedido = tempoAtual;
    Serial.println("Enviando REQBOIA...");
    loraESP.println("REQBOIA");
  }

  if (receiving_Data == true && (tempoAtual - tempoUltimoDado > 10000)) {
    Serial.println("ERRO: Tempo limite! Conexao com a boia perdida.");
    receiving_Data = false; 
    bufferLinha = "";       
  }

  while (loraESP.available()) {
    char c = loraESP.read();
    tempoUltimoDado = millis(); 
    receiving_Data = true;      

    if (c == '\r') {
      continue; 
    } 
    else if (c == '\n') {
      bufferLinha.trim();
      
      if (bufferLinha.length() > 0) {
        
        // A. Chegou ao Fim dos Dados?
        if (bufferLinha.indexOf("FIM_DADOS") != -1) {
          Serial.println("Fim dos dados alcancado.");
          
          // Limpa o FIM_DADOS e vê se sobrou algum número colado
          bufferLinha.replace("FIM_DADOS", "");
          if (bufferLinha.length() > 0) {
             File arquivo = SD.open(NOME_FICHEIRO_ESP, FILE_APPEND);
             if (arquivo) {
               arquivo.println(bufferLinha);
               arquivo.close();
             }
          }
          
          Serial.println("Cartao SD Salvo");
          delay(400); 
          loraESP.println("OK");
        
          receiving_Data = false;
          tempoUltimoPedido = millis(); 
        } 
        
        // B. Boia informou que está vazia?
        else if (bufferLinha.indexOf("VAZIO") != -1) {
          Serial.println("A boia informa que o cartao esta vazio.");
          receiving_Data = false;
          tempoUltimoPedido = millis();
        }
        
        else {
          Serial.println(bufferLinha);
          
          File arquivo = SD.open(NOME_FICHEIRO_ESP, FILE_APPEND);
          if (arquivo) {
            arquivo.println(bufferLinha);
            arquivo.close(
          } else {
            Serial.println("Erro Critico: Falha ao abrir /boia.csv no Cartao SD!");
          }
        }
      }
      bufferLinha = ""; // Esvazia para a próxima linha
    } 
    else {
      bufferLinha += c;
    }
  }
}