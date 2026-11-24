const int PINO_TURB = A2;
const int NUM_AMOSTRAS = 30;

const float VREF = 5.000;      // Meça a tensão exata no pino 5V com multímetro
const float ADC_RES = 1023.0;

// Variáveis de calibração
float vLimpo = 4.200; // Tensão em 0 NTU (será atualizada na calibração)

// Leitura filtrada por descarte e média
float lerTensaoTurbidez(int pino, int amostras) {
  analogRead(pino); // Descarte de chaveamento do canal do ADC
  delayMicroseconds(500);

  long soma = 0;
  for (int i = 0; i < amostras; i++) {
    soma += analogRead(pino);
    delay(5);
  }

  float adcMedio = (float)soma / (float)amostras;
  return (adcMedio * VREF) / ADC_RES;
}

// Conversão Tensão -> NTU
// Ajustada para a curva de transferência ótica do ST-100 / TSW
float calcularNTU(float tensao, float v0) {
  // Se a tensão for maior ou igual ao ponto de água limpa, considera 0 NTU
  if (tensao >= v0) return 0.0;

  // Curva de interpolação clássica para sensores baseados em fototransistor IR
  // Caso use aproximação linear simples de fábrica (0 a 1000 NTU):
  // Delta de ~1.7V entre água limpa (0 NTU) e turva (~1000 NTU)
  float ntu = -865.68 * tensao + (865.68 * v0);

  // Alternativa Polinomial típica do sensor (descomente se calibrado em bancada):
  // float ntu = -1120.4 * pow(tensao, 2) + 5742.3 * tensao - 4352.9;

  if (ntu < 0.0) ntu = 0.0;
  if (ntu > 800.0) ntu = 800.0; // Teto de medição
  return ntu;
}

void setup() {
  Serial.begin(115200);
  analogReference(DEFAULT);

  Serial.println(F("=================================================="));
  Serial.println(F(" CALIBRACAO DO SENSOR DE TURBIDEZ ST-100"));
  Serial.println(F(" Submerja o sensor em agua limpa (destilada)."));
  Serial.println(F(" Envie 'C' no Monitor Serial para gravar o 0 NTU."));
  Serial.println(F("=================================================="));
}

void loop() {
  static unsigned long tempoAnterior = 0;

  // Atualização a cada 500 ms
  if (millis() - tempoAnterior >= 500) {
    tempoAnterior = millis();

    float tensao = lerTensaoTurbidez(PINO_TURB, NUM_AMOSTRAS);
    float ntu = calcularNTU(tensao, vLimpo);

    Serial.print(F("Tensao: "));
    Serial.print(tensao, 4);
    Serial.print(F(" V | NTU estimado: "));
    Serial.println(ntu, 1);
  }

  // Recebe comando do usuário para calibração de zero
  if (Serial.available() > 0) {
    char cmd = Serial.read();
    if (cmd == 'C' || cmd == 'c') {
      Serial.println(F("\n[Calibrando...] Coletando amostras de agua limpa..."));
      vLimpo = lerTensaoTurbidez(PINO_TURB, 100);

      Serial.println(F("--- CALIBRACAO CONCLUIDA ---"));
      Serial.print(F("Constante V_LIMPO gravada: "));
      Serial.print(vLimpo, 4);
      Serial.println(F(" V"));
      Serial.println(F("Substitua essa constante no seu firmware principal!\n"));
    }
  }
}