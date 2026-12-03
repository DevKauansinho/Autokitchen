#include <Arduino.h>
#include <BLE.h>
#include <ESP32Servo.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

// ===============================
// CONFIGURACOES
// ===============================

#define DEVICE_NAME "AutoKitchen"

#define LIGHT_PIN 4
#define LM35_PIN  34
#define SERVO_PIN 13
#define GAS_PIN   35 // Pino analógico para o sensor MQ-5

#define SERVICE_UUID "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
#define RX_UUID      "6e400002-b5a3-f393-e0a9-e50e24dcca9e"
#define TX_UUID      "6e400003-b5a3-f393-e0a9-e50e24dcca9e"

#define STATUS_INTERVAL_MS 1000
#define TEMP_SAMPLE_INTERVAL_MS 50
#define ADVERTISING_RESTART_MS 500
#define PREFERRED_MTU 185

#define TEMP_ALERT_C 40.0f
#define GAS_ALERT_INCREMENT 700
#define GAS_ALERT_HYSTERESIS 150
#define GAS_ALERT_CONFIRM_MS 1500
#define GAS_ALERT_CLEAR_MS 1500
#define GAS_CALIBRATION_MS 30000

#define LM35_MV_PER_CELSIUS 10.0f
#define TEMP_FILTER_ALPHA 0.2f
#define TEMP_MIN_VALID (-10.0f)
#define TEMP_MAX_VALID 150.0f
#define WINDOW_OPEN_ANGLE 90
#define WINDOW_CLOSED_ANGLE 0

// ===============================
// VARIAVEIS
// ===============================

BLEServer bleServer;
BLEService bleService;
BLECharacteristic txCharacteristic;
BLECharacteristic rxCharacteristic;
BLEAdvertising advertising;
QueueHandle_t commandQueue = nullptr;

enum DeviceCommand {
  COMMAND_LIGHT_ON,
  COMMAND_LIGHT_OFF,
  COMMAND_ALERT_ON,
  COMMAND_ALERT_OFF,
  COMMAND_WINDOW_OPEN,
  COMMAND_WINDOW_CLOSE
};

volatile bool deviceConnected = false;

bool lightState = false;
bool alertState = false;

float temperatureC = NAN;
int gasValue = 0; // Variável que armazena a leitura do gás
int gasBaseline = -1;
int gasCalibrationSamples = 0;
long gasCalibrationSum = 0;
bool temperatureAlert = false;
bool gasAlert = false;
unsigned long calibrationStartedMs = 0;
unsigned long gasAboveThresholdSinceMs = 0;
unsigned long gasBelowClearThresholdSinceMs = 0;
volatile uint16_t negotiatedMtu = 23;

Servo servoMotor;
int servoAngle = 0;
bool windowState = false;

unsigned long lastStatusMs = 0;
unsigned long lastSampleMs = 0;
unsigned long disconnectMs = 0;
bool advertisingPending = false;

char jsonBuffer[160]; 

// ===============================
// LEITURA DOS SENSORES (LM35 e MQ-5)
// ===============================

void sampleSensors() {
  // 1. Leitura da Temperatura (LM35)
  int millivolts = analogReadMilliVolts(LM35_PIN);
  float celsius = millivolts / LM35_MV_PER_CELSIUS;

  if (celsius >= TEMP_MIN_VALID && celsius <= TEMP_MAX_VALID) {
    if (isnan(temperatureC)) {
      temperatureC = celsius;
    } else {
      temperatureC += TEMP_FILTER_ALPHA * (celsius - temperatureC);
    }
  }

  // 2. Leitura do Gás (MQ-5)
  gasValue = analogRead(GAS_PIN); 

  if (gasBaseline < 0) {
    if (calibrationStartedMs == 0) {
      calibrationStartedMs = millis();
    }

    if (millis() - calibrationStartedMs < GAS_CALIBRATION_MS) {
      gasCalibrationSum += gasValue;
      gasCalibrationSamples++;
    } else if (gasCalibrationSamples > 0) {
      int measuredBaseline = gasCalibrationSum / gasCalibrationSamples;
      if (measuredBaseline > 0) {
        gasBaseline = measuredBaseline;
        Serial.print("Base do MQ-5 calibrada: ");
        Serial.println(gasBaseline);
      } else {
        gasCalibrationSum = 0;
        gasCalibrationSamples = 0;
        calibrationStartedMs = millis();
        Serial.println("Leitura do MQ-5 zerada; aguardando leitura valida para calibrar.");
      }
    }
  }

  temperatureAlert = !isnan(temperatureC) && temperatureC >= TEMP_ALERT_C;
  unsigned long now = millis();
  int gasAlertThreshold = gasBaseline + GAS_ALERT_INCREMENT;
  bool gasAboveThreshold =
    gasBaseline > 0 && gasValue >= gasAlertThreshold;
  bool gasBelowClearThreshold =
    gasBaseline > 0 &&
    gasValue <= gasAlertThreshold - GAS_ALERT_HYSTERESIS;

  if (!gasAlert) {
    gasBelowClearThresholdSinceMs = 0;
    if (gasAboveThreshold) {
      if (gasAboveThresholdSinceMs == 0) {
        gasAboveThresholdSinceMs = now;
      } else if (now - gasAboveThresholdSinceMs >= GAS_ALERT_CONFIRM_MS) {
        gasAlert = true;
      }
    } else {
      gasAboveThresholdSinceMs = 0;
    }
  } else {
    gasAboveThresholdSinceMs = 0;
    if (gasBelowClearThreshold) {
      if (gasBelowClearThresholdSinceMs == 0) {
        gasBelowClearThresholdSinceMs = now;
      } else if (now - gasBelowClearThresholdSinceMs >= GAS_ALERT_CLEAR_MS) {
        gasAlert = false;
        gasBelowClearThresholdSinceMs = 0;
      }
    } else {
      gasBelowClearThresholdSinceMs = 0;
    }
  }

  alertState = temperatureAlert || gasAlert;
}

// ===============================
// ENVIO DE DADOS BLE
// ===============================

uint16_t maxNotificationPayload() {
  return negotiatedMtu > 3 ? (negotiatedMtu - 3) : 20;
}

void sendStatus() {
  if (!deviceConnected || !txCharacteristic || !bleServer) {
    return;
  }

  if (isnan(temperatureC)) {
    return;
  }

  uint16_t mtu = 0;
  for (const BLEConnInfo &connection : bleServer.getConnections()) {
    uint16_t peerMtu = connection.getMTU();
    if (peerMtu >= 23 && (mtu == 0 || peerMtu < mtu)) {
      mtu = peerMtu;
    }
  }
  if (mtu >= 23) {
    negotiatedMtu = mtu;
  }

  int written = snprintf(
    jsonBuffer,
    sizeof(jsonBuffer),
    "{\"luz\":%d,\"alerta\":%d,\"temperature\":%.1f,\"temperature_alert\":%d,\"gas\":%d,\"gas_baseline\":%d,\"gas_alert\":%d,\"janela\":%d}",
    lightState ? 1 : 0,
    alertState ? 1 : 0,
    temperatureC,
    temperatureAlert ? 1 : 0,
    gasValue,
    gasBaseline,
    gasAlert ? 1 : 0,
    windowState ? 1 : 0
  );

  if (written <= 0) return;
  if ((size_t)written >= sizeof(jsonBuffer) - 1) {
    Serial.println("JSON de status excedeu o buffer.");
    return;
  }

  jsonBuffer[written] = '\n';
  size_t length = (size_t)written + 1;
  size_t payloadLimit = maxNotificationPayload();

  for (size_t offset = 0; offset < length;) {
    size_t chunkLength = length - offset;
    if (chunkLength > payloadLimit) {
      chunkLength = payloadLimit;
    }

    txCharacteristic.setValue((const uint8_t *)(jsonBuffer + offset), chunkLength);
    if (!txCharacteristic.notify()) {
      Serial.println("Falha ao enviar notificacao BLE.");
      return;
    }
    offset += chunkLength;
  }

  Serial.print("Enviado pelo Bluetooth: ");
  Serial.print(jsonBuffer);
}

// ===============================
// RECEBIMENTO DE COMANDOS
// ===============================

void setup() {
  Serial.begin(115200);
  commandQueue = xQueueCreate(4, sizeof(DeviceCommand));
  if (commandQueue == nullptr) {
    Serial.println("Falha ao criar fila de comandos BLE.");
  }

  pinMode(LIGHT_PIN, OUTPUT);
  digitalWrite(LIGHT_PIN, LOW);

  servoMotor.attach(SERVO_PIN, 500, 2400);
  servoMotor.write(WINDOW_CLOSED_ANGLE);

  analogReadResolution(12);
  analogSetPinAttenuation(LM35_PIN, ADC_11db);
  analogSetPinAttenuation(GAS_PIN, ADC_11db); // Atenuação para o MQ-5

  Serial.println("\nIniciando AutoKitchen...");

  BTStatus bleStatus = BLE.begin(DEVICE_NAME);
  if (!bleStatus) {
    Serial.print("Falha ao iniciar BLE: ");
    Serial.println(bleStatus.toString());
    return;
  }

  bleStatus = BLE.setMTU(PREFERRED_MTU);
  if (!bleStatus) {
    Serial.print("Falha ao configurar MTU BLE: ");
    Serial.println(bleStatus.toString());
  }

  bleServer = BLE.createServer();
  if (!bleServer) {
    Serial.println("Falha ao criar servidor BLE.");
    BLE.end();
    return;
  }

  bleService = bleServer.createService(SERVICE_UUID);
  if (!bleService) {
    Serial.println("Falha ao criar servico BLE.");
    BLE.end();
    return;
  }

  txCharacteristic = bleService.createCharacteristic(
    TX_UUID,
    BLEProperty::Notify,
    BLEPermission::None
  );
  rxCharacteristic = bleService.createCharacteristic(
    RX_UUID,
    BLEProperty::Write | BLEProperty::WriteNR,
    BLEPermission::WriteOpen
  );
  if (!txCharacteristic || !rxCharacteristic) {
    Serial.println("Falha ao criar caracteristicas BLE.");
    BLE.end();
    return;
  }

  bleServer.onConnect([](BLEServer &, const BLEConnInfo &connection) {
    deviceConnected = true;
    advertisingPending = false;
    uint16_t mtu = connection.getMTU();
    if (mtu >= 23) negotiatedMtu = mtu;
    Serial.println("Aplicativo conectado!");
  });
  bleServer.onMtuChanged([](BLEServer &, const BLEConnInfo &, uint16_t mtu) {
    if (mtu >= 23) negotiatedMtu = mtu;
  });
  bleServer.onDisconnect([](BLEServer &server, const BLEConnInfo &, uint8_t) {
    deviceConnected = server.getConnectedCount() > 0;
    if (!deviceConnected) {
      negotiatedMtu = 23;
      disconnectMs = millis();
      advertisingPending = true;
    }
    Serial.println("Aplicativo desconectado!");
  });
  bleServer.advertiseOnDisconnect(false);

  rxCharacteristic.onWrite([](BLECharacteristic &characteristic, const BLEConnInfo &) {
    String command = characteristic.getStringValue();
    if (command.length() == 0) return;
    command.trim();

    DeviceCommand parsedCommand;
    if (command == "LIGHT:1") parsedCommand = COMMAND_LIGHT_ON;
    else if (command == "LIGHT:0") parsedCommand = COMMAND_LIGHT_OFF;
    else if (command == "ALERT:1") parsedCommand = COMMAND_ALERT_ON;
    else if (command == "ALERT:0") parsedCommand = COMMAND_ALERT_OFF;
    else if (command == "WINDOW:1") parsedCommand = COMMAND_WINDOW_OPEN;
    else if (command == "WINDOW:0") parsedCommand = COMMAND_WINDOW_CLOSE;
    else {
      Serial.print("Comando desconhecido: ");
      Serial.println(command);
      return;
    }

    if (commandQueue == nullptr ||
        xQueueSend(commandQueue, &parsedCommand, 0) != pdTRUE) {
      Serial.println("Fila de comandos ocupada; comando descartado.");
    }
  });

  bleStatus = bleServer.start();
  if (!bleStatus) {
    Serial.print("Falha ao iniciar servidor BLE: ");
    Serial.println(bleStatus.toString());
    BLE.end();
    return;
  }

  advertising = bleServer.getAdvertising();
  advertising.addServiceUUID(SERVICE_UUID);
  advertising.setName(DEVICE_NAME);
  advertising.setScanResponse(true);
  bleStatus = advertising.start();
  if (!bleStatus) {
    Serial.print("Falha ao iniciar anuncio BLE: ");
    Serial.println(bleStatus.toString());
    BLE.end();
    return;
  }

  sampleSensors();

  Serial.println("Bluetooth pronto! Nome: " + String(DEVICE_NAME));
  Serial.println("Aguardando conexao...");
}

void loop() {
  unsigned long now = millis();

  DeviceCommand command;
  while (commandQueue != nullptr &&
         xQueueReceive(commandQueue, &command, 0) == pdTRUE) {
    switch (command) {
      case COMMAND_LIGHT_ON:
        lightState = true;
        digitalWrite(LIGHT_PIN, HIGH);
        break;
      case COMMAND_LIGHT_OFF:
        lightState = false;
        digitalWrite(LIGHT_PIN, LOW);
        break;
      case COMMAND_ALERT_ON:
        alertState = true;
        break;
      case COMMAND_ALERT_OFF:
        alertState = false;
        break;
      case COMMAND_WINDOW_OPEN:
        windowState = true;
        servoMotor.write(WINDOW_OPEN_ANGLE);
        Serial.println("Janela ABERTA");
        break;
      case COMMAND_WINDOW_CLOSE:
        windowState = false;
        servoMotor.write(WINDOW_CLOSED_ANGLE);
        Serial.println("Janela FECHADA");
        break;
    }
  }

  if (now - lastSampleMs >= TEMP_SAMPLE_INTERVAL_MS) {
    lastSampleMs = now;
    sampleSensors();
  }


  if (advertisingPending && now - disconnectMs >= ADVERTISING_RESTART_MS) {
    BTStatus status = advertising.start();
    if (status) {
      advertisingPending = false;
      Serial.println("Bluetooth aguardando conexao...");
    } else {
      disconnectMs = now;
      Serial.print("Falha ao reiniciar anuncio BLE: ");
      Serial.println(status.toString());
    }
  }

  if (deviceConnected && now - lastStatusMs >= STATUS_INTERVAL_MS) {
    lastStatusMs = now;
    sendStatus();
  }

  delay(2);
}