
#include <Wire.h>
#include <Adafruit_BME280.h>
#include <LSM303.h>
#include <avr/wdt.h>
#include <SoftwareSerial.h>
#include <ModbusMaster.h>
#include <ModbusRTUComm.h>
#include <ModbusSlaveLogic.h>

// ============================================================
// ESTACAO METEOROLOGICA - ARDUINO MEGA 2560
//
// UM UNICO ESCRAVO MODBUS RTU:
// ID 10 - UV + CHUVA + BME280 + VENTO
//
// RS485 principal: Serial1, 9600 baud
// Pluviometro: SoftwareSerial, 4800 baud, ID 1
// ============================================================

#define DEBUG 1
#define USAR_WATCHDOG 0

#if DEBUG
  #define DBG_PRINT(x)   Serial.print(x)
  #define DBG_PRINTLN(x) Serial.println(x)
#else
  #define DBG_PRINT(x)
  #define DBG_PRINTLN(x)
#endif

// ============================================================
// MODBUS RTU - ESCRAVO UNICO ID 10
// ============================================================

const unsigned long BAUD_RS485 = 9600;
const byte DE_RE_MODBUS = 22;
const byte MODBUS_ID = 10;

ModbusRTUComm rtuComm(Serial1, DE_RE_MODBUS);
ModbusSlaveLogic logicModbus;

// Mapa unico de holding registers.
// Enderecos Modbus: 0 a 10.
enum {
  REG_UV = 0,
  REG_CHUVA_ACUMULADA = 1,
  REG_CHUVA_INCREMENTO = 2,
  REG_STATUS_CHUVA = 3,
  REG_TEMPERATURA = 4,
  REG_HUMIDADE = 5,
  REG_PRESSAO = 6,
  REG_HEADING = 7,
  REG_VELOCIDADE_VENTO = 8,
  REG_DIRECAO_VENTO = 9,
  REG_STATUS_VENTO = 10,
  TOTAL_REGISTOS = 11
};

uint16_t regsModbus[TOTAL_REGISTOS] = {0};

// Atende pedidos do mestre Modbus.
void pollTodos() {
  ModbusADU adu;

  if (rtuComm.readAdu(adu) == MODBUS_RTU_COMM_SUCCESS) {
    if (adu.getUnitId() == MODBUS_ID) {
      logicModbus.processPdu(adu);
      rtuComm.writeAdu(adu);
    }
  }

#if USAR_WATCHDOG
  wdt_reset();
#endif
}

// ============================================================
// SENSOR UV GUVA-S12SD
// ============================================================

#define PINO_GUVA A1

const float VREF = 5.0;
const float ADC_RES = 1023.0;
const unsigned long INTERVALO_UV = 1000;

unsigned long ultimaLeituraUV = 0;
int uvBruto = 0;
float uvVolts = 0;

void lerUV() {
  analogRead(PINO_GUVA);

  uvBruto = analogRead(PINO_GUVA);
  uvVolts = (uvBruto * VREF) / ADC_RES;

  float nivelUV = uvVolts * 10.0;

  if (nivelUV < 0.0) nivelUV = 0.0;
  if (nivelUV > 12.0) nivelUV = 12.0;

  // Registo 0: indice UV x10.
  regsModbus[REG_UV] = (uint16_t)(nivelUV * 10.0);
}

// ============================================================
// PLUVIOMETRO CWT-ORT-S
// Mega funciona como mestre Modbus para o pluviometro.
// ============================================================

#define SENSOR_RX 10
#define SENSOR_TX 3
#define SENSOR_RE_NEG 4
#define SENSOR_BAUD 4800
#define SENSOR_ID 1

SoftwareSerial sensorSerial(SENSOR_RX, SENSOR_TX);
ModbusMaster node;

float chuvaAcumuladaAnterior = 0.0;
unsigned long tempoUltimaGota = 0;

bool chovendo = false;
bool primeiraLeitura = true;

const unsigned long INTERVALO_LEITURA_SENSOR = 5000;
unsigned long ultimaLeituraSensor = 0;

const unsigned long INTERVALO_RETRY_CHUVA = 30000;
const byte FALHAS_ANTES_BACKOFF = 3;
byte falhasChuva = 0;

void preTransmissionSensor() {
  digitalWrite(SENSOR_RE_NEG, HIGH);
  delayMicroseconds(50);
}

void postTransmissionSensor() {
  delayMicroseconds(50);
  digitalWrite(SENSOR_RE_NEG, LOW);
}

void lerSensorChuva() {
  uint8_t result = node.readHoldingRegisters(0x0000, 1);

  if (result == node.ku8MBSuccess) {
    uint16_t raw_chuva = node.getResponseBuffer(0);
    float chuva_mm = raw_chuva / 10.0;

    if (primeiraLeitura) {
      chuvaAcumuladaAnterior = chuva_mm;
      primeiraLeitura = false;

      DBG_PRINT(F("Memoria do sensor de chuva: "));
      DBG_PRINT(chuva_mm);
      DBG_PRINTLN(F(" mm."));
    } else {
      float chuvaDesteCiclo =
        chuva_mm - chuvaAcumuladaAnterior;

      if (chuvaDesteCiclo > 0.0) {
        if (!chovendo) {
          DBG_PRINTLN(F(">>> COMECou A CHOVER! <<<"));
          chovendo = true;
        }

        regsModbus[REG_CHUVA_INCREMENTO] =
          (uint16_t)(chuvaDesteCiclo * 10.0);

        tempoUltimaGota = millis();
      }

      if (chovendo &&
          millis() - tempoUltimaGota > 10000UL) {
        DBG_PRINTLN(F(">>> A CHUVA PAROU. <<<"));
        chovendo = false;
      }

      chuvaAcumuladaAnterior = chuva_mm;
    }

    regsModbus[REG_CHUVA_ACUMULADA] = raw_chuva;
    regsModbus[REG_STATUS_CHUVA] = chovendo ? 1 : 0;

    falhasChuva = 0;
  } else {
#if DEBUG
    Serial.print(F("Erro ao ler chuva: 0x"));
    Serial.println(result, HEX);
#endif
    regsModbus[REG_STATUS_CHUVA] = 2;

    if (falhasChuva < 255) {
      falhasChuva++;
    }
  }
}

// ============================================================
// BME280
// ============================================================

#define BME_ADDR 0x76

Adafruit_BME280 bme;
bool bmeOk = false;

const unsigned long I2C_TIMEOUT_US = 3000;
const unsigned long INTERVALO_RETRY_BME = 5000;
unsigned long ultimaTentativaBME = 0;

const unsigned long INTERVALO_LEITURA_BME = 10000;
unsigned long ultimaLeituraBME = 0;
unsigned long contadorLeitura = 0;

bool iniciarBME() {
  bool ok = bme.begin(BME_ADDR);

  Wire.clearWireTimeoutFlag();

  if (ok) {
    DBG_PRINTLN(F("BME280 inicializado."));
  } else {
    DBG_PRINTLN(F("BME280 nao respondeu; sera tentado novamente."));
  }

  return ok;
}

void lerBME280() {
  if (!bmeOk) {
    if (millis() - ultimaTentativaBME >=
        INTERVALO_RETRY_BME) {
      ultimaTentativaBME = millis();
      bmeOk = iniciarBME();
    }

    if (!bmeOk) return;
  }

  float temperatura = bme.readTemperature();
  float umidade = bme.readHumidity();
  float pressao = bme.readPressure() / 100.0F;

  if (Wire.getWireTimeoutFlag()) {
    DBG_PRINTLN(F("AVISO: timeout I2C no BME280."));
    Wire.clearWireTimeoutFlag();
    bmeOk = false;
    ultimaTentativaBME = millis();
    return;
  }

  if (isnan(temperatura) ||
      isnan(umidade) ||
      isnan(pressao)) {
    DBG_PRINTLN(F("Leitura BME280 invalida; mantendo valores."));
    bmeOk = false;
    ultimaTentativaBME = millis();
    return;
  }

  // Temperatura assinada: conservar a representacao int16_t.
  regsModbus[REG_TEMPERATURA] =
    (uint16_t)(int16_t)(temperatura * 100.0);

  regsModbus[REG_HUMIDADE] =
    (uint16_t)(umidade * 100.0);

  regsModbus[REG_PRESSAO] =
    (uint16_t)(pressao * 10.0);

  contadorLeitura++;

  DBG_PRINT(F("Leitura BME "));
  DBG_PRINTLN(contadorLeitura);
}

// ============================================================
// VENTO: BUSSOLA + ANEMOMETRO + BIRUTA
// ============================================================

LSM303 compass;

uint16_t statusVento = 0;
bool bussolaOk = false;

const unsigned long INTERVALO_RETRY_BUSSOLA = 5000;
unsigned long ultimaTentativaBussola = 0;

#define BUSSOLA_ADDR 0x1D

bool iniciarBussola() {
  Wire.beginTransmission(BUSSOLA_ADDR);
  bool presente = (Wire.endTransmission() == 0);

  bool ok = false;

  if (presente) {
    compass.init(LSM303::device_D, LSM303::sa0_high);
    compass.setTimeout(50);
    compass.enableDefault();
    ok = true;
  }

  Wire.clearWireTimeoutFlag();
  return ok;
}

// Anemometro: pino D2.
#define PINO_ANEMOMETRO 2

volatile unsigned long pulsosAnemometro = 0;
volatile unsigned long ultimoPulsoUs = 0;

const unsigned long DEBOUNCE_US = 5000;

const unsigned long INTERVALO_VELOCIDADE = 2000;
const unsigned long INTERVALO_SENSORES = 50;

unsigned long tVelocidade = 0;
unsigned long tSensores = 0;

float velocidadeVento = 0.0;

// Biruta: pino A0.
#define PINO_DIRECAO A0

struct PontoCalibracao {
  int valorADC;
  int angulo;
};

const PontoCalibracao tabelaDirecao[] = {
  {141,   0},   // Norte
  {90,   90},   // Leste
  {58,  180},   // Sul
  {333, 270}    // Oeste
};

const int TOTAL_PONTOS =
  sizeof(tabelaDirecao) / sizeof(tabelaDirecao[0]);

int anguloBirutaMaisProximo(int valorLido) {
  int melhorIndice = 0;

  int menorDiferenca =
    abs(valorLido - tabelaDirecao[0].valorADC);

  for (int i = 1; i < TOTAL_PONTOS; i++) {
    int diferenca =
      abs(valorLido - tabelaDirecao[i].valorADC);

    if (diferenca < menorDiferenca) {
      menorDiferenca = diferenca;
      melhorIndice = i;
    }
  }

  return tabelaDirecao[melhorIndice].angulo;
}

void contarPulso() {
  unsigned long agora = micros();

  if (agora - ultimoPulsoUs >= DEBOUNCE_US) {
    pulsosAnemometro++;
    ultimoPulsoUs = agora;
  }
}

void calcularVelocidade(unsigned long agora) {
  noInterrupts();
  unsigned long pulsos = pulsosAnemometro;
  pulsosAnemometro = 0;
  interrupts();

  unsigned long intervalo = agora - tVelocidade;
  tVelocidade = agora;

  if (intervalo > 0) {
    float janela = intervalo / 1000.0;
    velocidadeVento = (pulsos / janela) * 2.4;
  }
}

void lerBussolaEBiruta() {
  regsModbus[REG_VELOCIDADE_VENTO] =
    (uint16_t)(velocidadeVento * 10.0);

  if (!bussolaOk) {
    statusVento |= 0x01;

    if (millis() - ultimaTentativaBussola >=
        INTERVALO_RETRY_BUSSOLA) {
      ultimaTentativaBussola = millis();
      bussolaOk = iniciarBussola();
    }

    regsModbus[REG_STATUS_VENTO] = statusVento;
    return;
  }

  statusVento &= ~0x01;

  compass.readMag();

  bool timeoutBussola = compass.timeoutOccurred();

  if (Wire.getWireTimeoutFlag() || timeoutBussola) {
    Wire.clearWireTimeoutFlag();

    statusVento |= 0x02;
    bussolaOk = false;
    ultimaTentativaBussola = millis();

    regsModbus[REG_STATUS_VENTO] = statusVento;

    DBG_PRINTLN(F("AVISO: falha na leitura da bussola."));
    return;
  }

  statusVento &= ~0x02;

  float intervaloX =
    (compass.m.x - compass.m_min.x) /
    (float)(compass.m_max.x - compass.m_min.x);

  float intervaloY =
    (compass.m.y - compass.m_min.y) /
    (float)(compass.m_max.y - compass.m_min.y);

  float mx = intervaloX * 2.0 - 1.0;
  float my = intervaloY * 2.0 - 1.0;

  float heading = atan2(my, mx) * 180.0 / PI;

  if (heading < 0) heading += 360.0;

  int anguloBiruta =
    anguloBirutaMaisProximo(analogRead(PINO_DIRECAO));

  int anguloBirutaCorrigido =
    (anguloBiruta + 180) % 360;

  int direcaoReal =
    ((int)heading + anguloBirutaCorrigido) % 360;

  regsModbus[REG_HEADING] = (uint16_t)heading;

  regsModbus[REG_VELOCIDADE_VENTO] =
    (uint16_t)(velocidadeVento * 10.0);

  regsModbus[REG_DIRECAO_VENTO] =
    (uint16_t)direcaoReal;

  regsModbus[REG_STATUS_VENTO] = statusVento;
}

// ============================================================
// DEBUG
// ============================================================

#if DEBUG

const unsigned long INTERVALO_DEBUG = 5000;
unsigned long ultimoDebug = 0;

void imprimirRegistradores() {
  Serial.println(F("===== MODBUS ID 10 - MAPA UNICO ====="));

  Serial.print(F("[0] UV: "));
  Serial.println(regsModbus[REG_UV] / 10.0, 1);

  Serial.print(F("    ADC UV: "));
  Serial.println(uvBruto);

  Serial.print(F("    Tensao UV: "));
  Serial.println(uvVolts, 3);

  Serial.print(F("[1] Chuva acumulada (mm): "));
  Serial.println(regsModbus[REG_CHUVA_ACUMULADA] / 10.0, 1);

  Serial.print(F("[2] Incremento chuva (mm): "));
  Serial.println(regsModbus[REG_CHUVA_INCREMENTO] / 10.0, 1);

  Serial.print(F("[3] Estado chuva: "));
  Serial.println(regsModbus[REG_STATUS_CHUVA]);

  Serial.print(F("[4] Temperatura (C): "));
  Serial.println((int16_t)regsModbus[REG_TEMPERATURA] / 100.0, 2);

  Serial.print(F("[5] Humidade (%): "));
  Serial.println(regsModbus[REG_HUMIDADE] / 100.0, 2);

  Serial.print(F("[6] Pressao (hPa): "));
  Serial.println(regsModbus[REG_PRESSAO] / 10.0, 1);

  Serial.print(F("[7] Heading (graus): "));
  Serial.println(regsModbus[REG_HEADING]);

  Serial.print(F("[8] Velocidade vento: "));
  Serial.println(regsModbus[REG_VELOCIDADE_VENTO] / 10.0, 1);

  Serial.print(F("[9] Direcao real (graus): "));
  Serial.println(regsModbus[REG_DIRECAO_VENTO]);

  Serial.print(F("[10] Estado vento: "));
  Serial.println(regsModbus[REG_STATUS_VENTO]);

  Serial.print(F("BME280: "));
  Serial.println(bmeOk ? F("OK") : F("SEM COMUNICACAO"));

  Serial.print(F("Bussola: "));
  Serial.println(bussolaOk ? F("OK") : F("SEM COMUNICACAO"));

  Serial.println();
}

#endif

// ============================================================
// SETUP
// ============================================================

void setup() {
#if USAR_WATCHDOG
  wdt_disable();
#endif

  delay(200);

#if DEBUG
  Serial.begin(115200);
  Serial.println(
    F("Estacao meteorologica - Modbus unico ID 10")
  );
#endif

  // Anemometro.
  pinMode(PINO_ANEMOMETRO, INPUT_PULLUP);

  attachInterrupt(
    digitalPinToInterrupt(PINO_ANEMOMETRO),
    contarPulso,
    FALLING
  );

  // I2C: BME280 + LSM303.
  Wire.begin();
  Wire.setClock(400000);
  Wire.setWireTimeout(I2C_TIMEOUT_US, true);

  // Calibracao da bussola.
  compass.m_min.x = -3355;
  compass.m_min.y = -3076;
  compass.m_min.z = 0;

  compass.m_max.x = 2381;
  compass.m_max.y = 1190;
  compass.m_max.z = 1;

  bussolaOk = iniciarBussola();
  ultimaTentativaBussola = millis();

  if (!bussolaOk) {
    statusVento |= 0x01;
    DBG_PRINTLN(F("Bussola nao encontrada."));
  }

  // BME280.
  bmeOk = iniciarBME();
  ultimaTentativaBME = millis();

  // Pluviometro.
  pinMode(SENSOR_RE_NEG, OUTPUT);
  digitalWrite(SENSOR_RE_NEG, LOW);

  sensorSerial.begin(SENSOR_BAUD);

  node.begin(SENSOR_ID, sensorSerial);
  node.preTransmission(preTransmissionSensor);
  node.postTransmission(postTransmissionSensor);
  node.idle(pollTodos);

  // UV.
  analogReference(DEFAULT);

  // Configurar mapa Modbus unico.
  logicModbus.configureHoldingRegisters(
    regsModbus,
    TOTAL_REGISTOS
  );

  // RS485 principal - mestre consulta ID 10.
  Serial1.begin(BAUD_RS485);
  rtuComm.begin(BAUD_RS485);

  // Inicializar temporizadores para evitar calculos incorretos.
  unsigned long agora = millis();

  tVelocidade = agora;
  tSensores = agora;

  ultimaLeituraUV = agora;
  ultimaLeituraSensor = agora;
  ultimaLeituraBME = agora;
  ultimoDebug = agora;

  DBG_PRINTLN(F("Sistema inicializado. Escravo Modbus ID 10."));

#if USAR_WATCHDOG
  wdt_enable(WDTO_4S);
#endif
}

// ============================================================
// LOOP
// ============================================================

void loop() {
  pollTodos();

  unsigned long agora = millis();

  // UV: a cada 1 segundo.
  if (agora - ultimaLeituraUV >= INTERVALO_UV) {
    ultimaLeituraUV = agora;
    lerUV();
  }

  // Velocidade do vento: a cada 2 segundos.
  if (agora - tVelocidade >= INTERVALO_VELOCIDADE) {
    calcularVelocidade(agora);
  }

  // Bussola + biruta: a cada 50 ms.
  if (agora - tSensores >= INTERVALO_SENSORES) {
    tSensores = agora;
    lerBussolaEBiruta();
  }

  // Pluviometro: 5 s; em falha repetida, 30 s.
  unsigned long intervaloChuva =
    (falhasChuva >= FALHAS_ANTES_BACKOFF)
      ? INTERVALO_RETRY_CHUVA
      : INTERVALO_LEITURA_SENSOR;

  if (agora - ultimaLeituraSensor >= intervaloChuva) {
    ultimaLeituraSensor = agora;
    lerSensorChuva();
  }

  // BME280: a cada 10 segundos.
  if (agora - ultimaLeituraBME >= INTERVALO_LEITURA_BME) {
    ultimaLeituraBME = agora;
    lerBME280();
  }

#if DEBUG
  if (agora - ultimoDebug >= INTERVALO_DEBUG) {
    ultimoDebug = agora;
    imprimirRegistradores();
  }
#endif

#if USAR_WATCHDOG
  wdt_reset();
#endif
}
