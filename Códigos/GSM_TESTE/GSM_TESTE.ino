// Define o modelo exato para a biblioteca
#define TINY_GSM_MODEM_SIM808
#include <TinyGsmClient.h>
#include <HardwareSerial.h>

// --- ATENÇÃO: COLOQUE AQUI OS DADOS DA SUA OPERADORA ---
const char apn[]  = "arqia.br"; // Em alguns fornecedores pode ser "m2m.datora.br"
const char user[] = "arqia";
const char pass[] = "arqia";

// Usamos a Serial1 do Mega (Pinos 18 e 19)
#define SerialGSM Serial2

// Cria o modem na memória
TinyGsm modem(SerialGSM);

void setup() {
  Serial.begin(115200); // Para lermos no PC
  delay(10);
  
  // A placa da Usina Info costuma vir de fábrica comunicando a 9600 bps
  SerialGSM.begin(9600);
  
  Serial.println("A procurar o modulo SIM808...");
  
  // Tenta acordar e inicializar o módulo GSM
  if (!modem.restart()) {
    Serial.println("ERRO: O SIM808 nao respondeu! Verifique se os fios TX/RX estao cruzados corretamente e se o VMCU esta ligado aos 5V.");
    while (true); 
  }
  Serial.println(">>> SIM808 Inicializado com Sucesso!");

  // Pede para se registar na torre de celular (Pode demorar uns segundos)
  Serial.print("A aguardar sinal da rede GSM...");
  if (!modem.waitForNetwork()) {
    Serial.println(" Falha! O chip esta sem sinal ou mal inserido.");
    while (true);
  }
  Serial.println(" Conectado a antena da operadora!");

  // Tenta ligar a internet (Dados Moveis 2G/GPRS)
  Serial.print("A conectar a internet via GPRS...");
  if (!modem.gprsConnect(apn, user, pass)) {
    Serial.println(" Falha no APN ou chip sem saldo/dados moveis.");
    while (true);
  }
  Serial.println(" >>> GPRS ONLINE! A Boia tem internet pronta a usar.");
}

void loop() {
  // O código para enviar os ficheiros ficará aqui
}