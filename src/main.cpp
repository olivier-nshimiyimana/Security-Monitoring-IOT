#include <Arduino.h>

#define TINY_GSM_MODEM_SIM800
#define TINY_GSM_RX_BUFFER 1024

#include <TinyGsmClient.h>

// ==========================================
// 1. TTGO T-CALL INTERNAL PINS (DO NOT EDIT)
// ==========================================
#define MODEM_RST 5
#define MODEM_PWKEY 4
#define MODEM_POWER_ON 23
#define MODEM_TX 27
#define MODEM_RX 26

// ==========================================
// 2. YOUR TEST BUTTON PIN
// ==========================================
#define PANIC_BTN_PIN 14 // Connect one leg of your red button to GPIO 14, the other leg to GND

// ==========================================
// 3. TEST CONFIGURATION (UPDATE YOUR NUMBER)
// ==========================================
const char DEVICE_ID[] = "TEST-BOX-01";
const char HOUSE_LAT[] = "-1.944100"; // Kigali test coordinates
const char HOUSE_LON[] = "30.061900";
const char LANDMARK[] = "LUBUMBASHI Bench Prototype";

// Put your Philips S8325 SIM number here (e.g., "+25078XXXXXXX")
const char OFFICER_PHONE[] = "+250733813018";

HardwareSerial SerialAT(1);
TinyGsm modem(SerialAT);

unsigned long lastAlertTime = 0;
const unsigned long COOLDOWN_MS = 20000; // 20s cooldown between presses

void initModem()
{
  pinMode(MODEM_PWKEY, OUTPUT);
  pinMode(MODEM_RST, OUTPUT);
  pinMode(MODEM_POWER_ON, OUTPUT);

  digitalWrite(MODEM_PWKEY, LOW);
  digitalWrite(MODEM_RST, HIGH);
  digitalWrite(MODEM_POWER_ON, HIGH);

  SerialAT.begin(115200, SERIAL_8N1, MODEM_RX, MODEM_TX);
  delay(3000);

  Serial.println("[MODEM] Restarting SIM800L...");
  modem.restart();

  SerialAT.println("AT+CLIP=1");
  delay(200);
  SerialAT.println("AT+CMGF=1");
  delay(200);

  Serial.println("[MODEM] Waiting for cellular tower...");
  if (modem.waitForNetwork(60000L))
  {
    Serial.println("[MODEM] SUCCESS! Connected to network.");
    Serial.print("[MODEM] Signal Quality (0-31): ");
    Serial.println(modem.getSignalQuality());
  }
  else
  {
    Serial.println("[MODEM] Network timeout! Check antenna & SIM PIN.");
  }
}

void triggerOfflineTestAlert()
{
  Serial.println("\n🚨 [ALARM] RED BUTTON PRESSED! Dispatching offline alert...");

  if (!modem.isNetworkConnected())
  {
    modem.waitForNetwork(15000L);
  }

  // 1. Send Offline Location SMS to Philips S8325
  String smsPayload = "ALERT#PANIC#ID:" + String(DEVICE_ID) +
                      "#GPS:" + String(HOUSE_LAT) + "," + String(HOUSE_LON) +
                      "#REF:" + String(LANDMARK);

  bool smsSent = modem.sendSMS(OFFICER_PHONE, smsPayload);
  Serial.println(smsSent ? "[SMS] Location SMS sent!" : "[SMS] SMS failed (check airtime), proceeding to call...");
  delay(1000);

  // 2. Dial Philips S8325 directly so it rings aloud
  Serial.print("[CALL] Dialing officer phone: ");
  Serial.println(OFFICER_PHONE);
  SerialAT.print("ATD");
  SerialAT.print(OFFICER_PHONE);
  SerialAT.println(";");

  // Let it ring for 20 seconds
  delay(20000);

  // Hang up cleanly
  SerialAT.println("ATH");
  Serial.println("[CALL] Call ended. Ready for next test.\n");
}

void setup()
{
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== SECURITY EXPRESS 1-BUTTON BENCH TEST ===");

  pinMode(PANIC_BTN_PIN, INPUT_PULLUP);
  initModem();

  Serial.println("✅ SYSTEM READY: Press the red push-button to trigger alert!");
}

void loop()
{
  // Button pressed = LOW
  if (digitalRead(PANIC_BTN_PIN) == LOW && (millis() - lastAlertTime > COOLDOWN_MS))
  {
    lastAlertTime = millis();
    triggerOfflineTestAlert();
  }
  delay(50);
}
