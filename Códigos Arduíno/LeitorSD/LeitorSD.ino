#include <SPI.h>
#include <SD.h>

const int pinoCS = 53;

void setup() {
  Serial.begin(9600);
  while (!Serial) { ; } 

  // Configura o pino CS como saída antes de iniciar
  pinMode(pinoCS, OUTPUT);

  Serial.println("  LENDO ARQUIVO DO CARTAO SD...");

  if (!SD.begin(pinoCS)) {
    Serial.println("ERRO: Cartao falhou ou nao esta presente.");
    while (1); 
  }
  File arquivo = SD.open("dados.csv");
  //SD.remove("dados.csv");// -> apaga os dados
  if (arquivo) {
    Serial.println("--- CONTEUDO DE dados.csv ---");
    
    // Lê e imprime caractere por caractere até o final do documento
    while (arquivo.available()) {
      Serial.write(arquivo.read());
    }
    
    arquivo.close(); // Fecha o arquivo para liberar a memória
    
    Serial.println("Leitura concluida.");
  } else {
    Serial.println("ERRO: Nao foi possivel abrir o arquivo 'dados.csv'.");
  }
}

void loop() {
  // A leitura ocorre apenas uma vez no setup
}