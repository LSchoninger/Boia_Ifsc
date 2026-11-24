/*
 * Firmware: Integração V1.02
 *
 *
 * ------------------------ Escopo ------------------------
 * Firmware desenvolvido para integrar leituras de sensores (abaixo da água):
 *  - Condutividade;
 *  - Turbidez (ST100);
 *  - Shield AcquaNativa AcquaShield-OD (Oxigenação + Temperatura).
 * Organiza os valores lido em registradores para leitura pelo mestre (RS485).
 * Imprime os valores em display OLED e na porta serial (USB Arduino).
 *
 *
 * ------------------------ Equipe ------------------------
 *
 * Luís Fernando Truppel
 * Raphael Ferreira Regner
 *
 * Equipe 2 ID 20 - Qualidade da Água
 * Projeto Integrador I
 * CST em Eletrônica Industrial
 * IFSC - Campus Florianópolis
 * 2026/2
 *
 *
 * ------------------------ Histórico ------------------------
 * 
 * V1.00 - Desenvolvido firmware para integração de leituras de sensores condutividade,
 *         turbidez e temperatura, e impressão dos valores em display OLED.
 *
 *        03/09/2026
 *        Luís Fernando Truppel
 *        Raphael Ferreira Regner
 *
 * V1.01 - Alterado o escopo do firmware, passou-se a utilizar o AcquaShield-OD (oxigenação),
 *         o qual já integra leitura de temperatura, necessária inclusão de mySerial.listen()
 *         na biblioteca do shield.
 *         Adicionada comunicação com mestre concentrador (segunda rede RS485);
 *
 *        17/09/2026
 *        Luís Fernando Truppel
 *        Raphael Ferreira Regner
 *
 * V1.02 - Alterado o escopo do firmware, incluída leitura do sensor de pH, integrado  
 *         código inicialmente desenvolvido pela Equipe 1 - ID10 (Caroline e Tiago).
 *         Programa portado para o ATMega2560 (Arduino Mega).
 *
 *        15/10/2026
 *        Caroline Machado da Rosa
 *        Luís Fernando Truppel
 *        Raphael Ferreira Regner
 */

#include <Wire.h>
#include "SSD1306Ascii.h"
#include "SSD1306AsciiWire.h"
#include <ModbusMaster.h>
#include <ModbusRTUSlave.h>
#include "AcquaShield.h"


// ============================================================
// ============= CONFIGURAÇÕES DE PINOS E DISPLAY =============
// ============================================================

// ======================= Display ============================
SSD1306AsciiWire display;

// ======================= Turbidez ===========================
#define PINO_TURBIDEZ A0
const int SAMPLES_TURB = 30; 
const float TENSAO_AGUA_LIMPA = 3.30; 
const float NTU_MAX = 3000.0;
const float SLOPE_TURBIDEZ = NTU_MAX / (0.0 - TENSAO_AGUA_LIMPA);

// ========================== PH ==============================
#define PH_PIN A1
const int SAMPLES_PH = 15;
const float VREF = 5.0;
const float ADC_RES = 1023.0;

float PH4_TENSAO = 2.830;
float PH10_TENSAO = 2.2532;
float m_ph = (10.0 - 4.0) / (PH10_TENSAO - PH4_TENSAO);

// ================= Oxigenação e Temperatura =================
ODShield Shield_OD;

// ======= 1ª REDE RS485: MESTRE (Leitura do Sensor EC) =======
#define CTRL_EC 4   
ModbusMaster nodeEC;
// Callbacks exigidos pela ModbusMaster
void preTransmissionEC() { digitalWrite(CTRL_EC, HIGH); }
void postTransmissionEC() { digitalWrite(CTRL_EC, LOW); }

// == 2ª REDE RS485: ESCRAVO (Comunicação com o Mestre Central) =
#define CTRL_REDE 6
#define SLAVE_ID 20 // ID da sua boia na rede geral
// O construtor já recebe a Serial e o Pino de Controle automaticamente
ModbusRTUSlave mb_slave(Serial2, CTRL_REDE); 
// Array que servirá como mapa de memória (Holding Registers 0, 1, 2, 3 e 4)
uint16_t holdingRegisters[5];


// ============================================================
// TEMPORIZAÇÃO E VARIÁVEIS GLOBAIS
// ============================================================
unsigned long tempoAnterior = 0;
const unsigned long INTERVALO_LEITURA = 2000; // Atualiza sensores a cada 2s

float temperatura = 0.0;
float oxigenacao = 0.0;
float ntu = 0.0;
float condutividade = 0.0;

// Filtro Mediana
float lerAdcMediana(int pino, int amostras) {
  int valores[amostras];
  for (int i = 0; i < amostras; i++) {
    valores[i] = analogRead(pino);
    delay(5);
  }
  for (int i = 0; i < amostras - 1; i++) {
    for (int j = i + 1; j < amostras; j++) {
      if (valores[j] < valores[i]) {
        int temp = valores[i];
        valores[i] = valores[j];
        valores[j] = temp;
      }
    }
  }
  if (amostras % 2 == 0) return (valores[amostras / 2] + valores[(amostras / 2) - 1]) / 2.0;
  else return valores[amostras / 2];
}


void setup() {
  Serial.begin(9600);
  Serial.println(F("Iniciando Sistema Coletor..."));

  // Inicializa OLED
  Wire.begin();
  display.begin(&Adafruit128x64, 0x3C);
  display.setFont(Adafruit5x7);
  display.print("Iniciando ...");

  //Inicializa Shield de Oxigigenação e Temperatura
  Shield_OD.init();
  od_type = mgl;  //Inicializa variável externa para indicar tipo de impressão de OD

  // Inicializa Rede Mestre (UART1 - Sensor EC)
  pinMode(CTRL_EC, OUTPUT);
  digitalWrite(CTRL_EC, LOW);
  Serial1.begin(9600);
  nodeEC.begin(1, Serial1); 
  nodeEC.preTransmission(preTransmissionEC);
  nodeEC.postTransmission(postTransmissionEC);
  // Inicializa Rede Escrava (UART2)
  Serial2.begin(9600);
  // Vincula o array de memória à biblioteca Escrava
  mb_slave.configureHoldingRegisters(holdingRegisters, 5);
  mb_slave.begin(SLAVE_ID, 9600); 
}

bool sem_requisicao = 0;

void loop() {
  // TEMPORIZADOR NÃO-BLOQUEANTE PARA SENSORES
  unsigned long tempoAtual = millis();

  if ((tempoAtual - tempoAnterior >= INTERVALO_LEITURA) && sem_requisicao) {
    tempoAnterior = tempoAtual; 
    
    // --- LEITURA OXIGENAÇÃO E TEMPERATURA ---
    temperatura = Shield_OD.temp();
    oxigenacao = Shield_OD.OD();

    // --- LEITURA TURBIDEZ ---
    float adcMedio = lerAdcMediana(PINO_TURBIDEZ, SAMPLES_TURB);
    float tensaoTurb = (adcMedio * 5.0) / 1023.0;
    ntu = SLOPE_TURBIDEZ * (tensaoTurb - TENSAO_AGUA_LIMPA);
    if (ntu < 0) ntu = 0;
    if (ntu > 3000) ntu = 3000;

    // --- LEITURA CONDUTIVIDADE (EC) ---
    uint8_t resultado = nodeEC.readHoldingRegisters(0x0001, 1); 
    if (resultado == nodeEC.ku8MBSuccess) {
      condutividade = nodeEC.getResponseBuffer(0) / 10.0; 
    }

    // --- LEITURA SENSOR DE pH ---
    float adcPinoPH = lerAdcMediana(PH_PIN, SAMPLES_PH);
    float tensaoPH = (adcPinoPH * VREF) / ADC_RES;
    
    // Interpolação linear de dois pontos
    float valorPH = 4.0 + ((tensaoPH - PH4_TENSAO) * (10.0 - 4.0) / (PH10_TENSAO - PH4_TENSAO));

    // Trava de limites para evitar exibição de valores fora da escala
    if (valorPH < 0.0) valorPH = 0.0;
    if (valorPH > 14.0) valorPH = 14.0;

    // --- ATUALIZA O ARRAY MODBUS (O MESTRE LERÁ ISSO) ---
    holdingRegisters[0] = (uint16_t)(temperatura * 10.0);
    holdingRegisters[1] = (uint16_t)(oxigenacao * 10.0);
    holdingRegisters[2] = (uint16_t)(ntu * 10.0);
    holdingRegisters[3] = (uint16_t)(condutividade * 10.0);
    holdingRegisters[4] = (uint16_t)(valorPH * 100.0);

    // --- ATUALIZAÇÃO DO DISPLAY OLED ---
    display.clear(); 
    display.set1X(); 
    display.print(F("Cond: "));
    display.print(condutividade);
    display.println(F(" uS/cm"));
    display.println(F("---------------------")); 
    display.print(F("Turb: "));
    display.print((int)ntu);
    display.println(F(" NTU"));
    display.println(F("---------------------"));
    display.print(F("Temp: "));
    display.print(temperatura, 1);
    display.println(F(" C"));
    display.print(F("Oxi: "));
    display.print(oxigenacao, 1);
    display.println(F(" mg/L"));
    display.print(F("pH: "));
    display.print(valorPH, 1);
    
    // --- DEPURAÇÃO ---
    Serial.println(F("Sensores lidos! Dados atualizados no Modbus."));
    /*Serial.println(temperatura);
    Serial.println(oxigenacao);
    Serial.println(ntu);
    Serial.println(condutividade);*/
    Serial.println(holdingRegisters[0]);
    Serial.println(holdingRegisters[1]);
    Serial.println(holdingRegisters[2]);
    Serial.println(holdingRegisters[3]);
    Serial.println(holdingRegisters[4]);
  }

  // ATENDIMENTO AO MESTRE CENTRAL (Roda contínuo em background)
  // Verifica se o Mestre Central fez alguma pergunta e responde automaticamente
  sem_requisicao = mb_slave.poll();
}