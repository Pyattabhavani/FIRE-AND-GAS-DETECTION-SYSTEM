#define BLYNK_TEMPLATE_ID "TMPL3R04T5r3g"
#define BLYNK_TEMPLATE_NAME "Smart Fire Gas Safety System"
#define BLYNK_AUTH_TOKEN "joa_gOgNooLPXcxTCV9wbM5101C3MB8F"

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// =====================================================
// WIFI
// =====================================================

char ssid[] = "Wokwi-GUEST";
char pass[] = "";

// =====================================================
// BLYNK TIMER
// =====================================================

BlynkTimer timer;

// =====================================================
// PIN DEFINITIONS
// =====================================================

#define SERVO_PIN 13
#define BUZZER_PIN 27

#define LED_GREEN 25
#define LED_YELLOW 26
#define LED_RED 14

// EXHAUST FAN - A4988 STEPPER
#define FAN_STEP 18
#define FAN_DIR 19
#define FAN_EN 5

// LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

Servo sprinklerServo;

// =====================================================
// FIRE THRESHOLDS
// =====================================================

const float FIRE_SAFE = 35.0;
const float FIRE_WARNING = 50.0;
const float FIRE_DETECTED = 60.0;

// =====================================================
// GAS THRESHOLDS
// =====================================================

const int GAS_NORMAL = 300;
const int GAS_WARNING = 600;
const int GAS_DETECTED = 800;

// =====================================================
// AUTOMATIC TEST VALUES
// =====================================================

float testTemperature[] =
{
    22, 40, 55, 65, 22, 22, 22, 70
};

int testGas[] =
{
    200, 200, 200, 200, 500, 700, 900, 900
};

const int numberOfTests = 8;

// =====================================================
// CURRENT SYSTEM VALUES
// =====================================================

float currentTemperature = 0;
int currentGas = 0;

// =====================================================
// BLYNK STATUS VARIABLES
// =====================================================

String fireStatus = "SAFE";
String gasStatus = "NORMAL";
String systemStatus = "NORMAL";

int sprinklerStatus = 0;
int fanStatus = 0;
int buzzerStatus = 0;

int greenStatus = 0;
int yellowStatus = 0;
int redStatus = 0;

// =====================================================
// ALERT CONTROL
// =====================================================

bool fireAlertSent = false;
bool gasAlertSent = false;
bool emergencyAlertSent = false;

// =====================================================
// CONNECTION STATUS
// =====================================================

bool wifiConnected = false;
bool blynkConnected = false;

unsigned long lastBlynkAttempt = 0;

// =====================================================
// FUNCTION DECLARATIONS
// =====================================================

void processSystem(float temperature, int gas);

void showValuesOnLCD(float temperature, int gas);

void printFireStage(float temperature);
void printGasStage(int gas);

void setNormal();
void setWarning();
void setEmergency();

void fanON();
void fanOFF();

void runFanFor(unsigned long duration);

void sendDataToBlynk();

void updateFireStatus(float temperature);
void updateGasStatus(int gas);

void sendBlynkAlerts(
    float temperature,
    int gas,
    bool fireDetected,
    bool gasDetected
);

void connectWiFiAndBlynk();

// =====================================================
// SETUP
// =====================================================

void setup()
{
    Serial.begin(115200);

    // I2C
    Wire.begin(21, 22);

    // LCD
    lcd.init();
    lcd.backlight();

    // LEDs
    pinMode(LED_GREEN, OUTPUT);
    pinMode(LED_YELLOW, OUTPUT);
    pinMode(LED_RED, OUTPUT);

    // BUZZER
    pinMode(BUZZER_PIN, OUTPUT);

    // A4988 STEPPER FAN
    pinMode(FAN_STEP, OUTPUT);
    pinMode(FAN_DIR, OUTPUT);
    pinMode(FAN_EN, OUTPUT);

    digitalWrite(FAN_STEP, LOW);
    digitalWrite(FAN_DIR, HIGH);

    fanOFF();

    // SPRINKLER SERVO
    sprinklerServo.attach(SERVO_PIN);
    sprinklerServo.write(0);

    // NORMAL STARTING CONDITION
    setNormal();

    // STARTUP LCD
    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("SMART FIRE & GAS");

    lcd.setCursor(0, 1);
    lcd.print("SAFETY SYSTEM");

    delay(2000);

    // SERIAL INFORMATION

    Serial.println();
    Serial.println("================================================");
    Serial.println("       SMART FIRE & GAS SAFETY SYSTEM");
    Serial.println("================================================");

    Serial.println();
    Serial.println("AUTOMATIC DEMONSTRATION MODE");

    Serial.println();
    Serial.println("TEMPERATURE LEVELS:");
    Serial.println("< 35 C       = SAFE");
    Serial.println("35 - 49 C    = WARNING");
    Serial.println("50 - 59 C    = FIRE WARNING");
    Serial.println(">= 60 C      = FIRE DETECTED");

    Serial.println();
    Serial.println("GAS LEVELS:");
    Serial.println("< 300        = NORMAL");
    Serial.println("300 - 599    = WARNING");
    Serial.println("600 - 799    = HIGH");
    Serial.println(">= 800       = GAS DETECTED");

    Serial.println();
    Serial.println("EXHAUST FAN:");
    Serial.println("Gas >= 300   = FAN ON");
    Serial.println("Gas < 300    = FAN OFF");

    Serial.println();
    Serial.println("================================================");

    // WIFI + BLYNK CONNECTION
    connectWiFiAndBlynk();

    // BLYNK TIMER
    timer.setInterval(1000L, sendDataToBlynk);

    delay(2000);

    lcd.clear();
}

// =====================================================
// WIFI + BLYNK CONNECTION
// =====================================================

void connectWiFiAndBlynk()
{
    Serial.println();
    Serial.println("================================");
    Serial.println("       WIFI CONNECTION TEST");
    Serial.println("================================");

    // START WIFI

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, pass);

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("CONNECTING WIFI");

    Serial.print("Connecting to WiFi");

    int wifiAttempts = 0;

    while (
        WiFi.status() != WL_CONNECTED &&
        wifiAttempts < 20
    )
    {
        delay(500);
        Serial.print(".");
        wifiAttempts++;
    }

    Serial.println();

    // WIFI RESULT

    if (WiFi.status() == WL_CONNECTED)
    {
        wifiConnected = true;

        Serial.println("WIFI CONNECTED!");

        Serial.print("WiFi SSID: ");
        Serial.println(WiFi.SSID());

        Serial.print("IP Address: ");
        Serial.println(WiFi.localIP());

        Serial.print("Signal Strength: ");
        Serial.print(WiFi.RSSI());
        Serial.println(" dBm");

        // LCD WIFI STATUS

        lcd.clear();

        lcd.setCursor(0, 0);
        lcd.print("WIFI: CONNECTED");

        lcd.setCursor(0, 1);
        lcd.print("BLYNK CONNECTING");

        delay(1000);

        // CONFIGURE BLYNK

        Serial.println("--------------------------------");
        Serial.println("Connecting to Blynk...");

        Blynk.config(BLYNK_AUTH_TOKEN);

        // Try Blynk connection for 10 seconds

        if (Blynk.connect(10000))
        {
            blynkConnected = true;

            Serial.println("BLYNK CONNECTED!");

            lcd.clear();

            lcd.setCursor(0, 0);
            lcd.print("WIFI: CONNECTED");

            lcd.setCursor(0, 1);
            lcd.print("BLYNK: CONNECTED");

            delay(3000);
        }
        else
        {
            blynkConnected = false;

            Serial.println("BLYNK NOT CONNECTED");

            lcd.clear();

            lcd.setCursor(0, 0);
            lcd.print("WIFI: CONNECTED");

            lcd.setCursor(0, 1);
            lcd.print("BLYNK: FAILED");

            delay(3000);
        }
    }
    else
    {
        wifiConnected = false;
        blynkConnected = false;

        Serial.println("WIFI CONNECTION FAILED!");

        lcd.clear();

        lcd.setCursor(0, 0);
        lcd.print("WIFI: FAILED");

        lcd.setCursor(0, 1);
        lcd.print("CHECK CONNECTION");

        delay(3000);
    }

    Serial.println("================================");
}

// =====================================================
// MAIN LOOP WITH AUTOMATIC RECONNECTION
// =====================================================

void loop()
{
    // RECONNECT WIFI IF DISCONNECTED

    static unsigned long lastWiFiAttempt = 0;

    if (WiFi.status() != WL_CONNECTED)
    {
        wifiConnected = false;
        blynkConnected = false;

        if (millis() - lastWiFiAttempt >= 5000)
        {
            lastWiFiAttempt = millis();

            Serial.println("Wi-Fi disconnected. Reconnecting...");

            WiFi.reconnect();
        }
    }
    else
    {
        wifiConnected = true;
    }

    // RECONNECT BLYNK

    if (wifiConnected)
    {
        if (Blynk.connected())
        {
            blynkConnected = true;
            Blynk.run();
        }
        else
        {
            blynkConnected = false;

            if (millis() - lastBlynkAttempt >= 5000)
            {
                lastBlynkAttempt = millis();

                Serial.println("Blynk disconnected. Retrying...");

                if (Blynk.connect(3000))
                {
                    blynkConnected = true;

                    Serial.println("BLYNK CONNECTED!");
                }
                else
                {
                    Serial.println("BLYNK STILL NOT CONNECTED");
                }
            }
        }
    }

    if (Blynk.connected())
    {
        Blynk.run();
    }

    timer.run();

    // AUTOMATIC DEMONSTRATION

    for (int i = 0; i < numberOfTests; i++)
    {
        processSystem(
            testTemperature[i],
            testGas[i]
        );

        if (WiFi.status() == WL_CONNECTED)
        {
            wifiConnected = true;

            if (
                !Blynk.connected() &&
                millis() - lastBlynkAttempt >= 5000
            )
            {
                lastBlynkAttempt = millis();

                Serial.println("Retrying Blynk connection...");

                Blynk.connect(3000);
            }
        }

        if (Blynk.connected())
        {
            blynkConnected = true;
            Blynk.run();
        }
        else
        {
            blynkConnected = false;
        }

        timer.run();

        delay(1000);
    }

    Serial.println();
    Serial.println("================================================");
    Serial.println("DEMONSTRATION CYCLE COMPLETED");
    Serial.println("RESTARTING...");
    Serial.println("================================================");

    delay(3000);
}

// =====================================================
// MAIN SYSTEM
// =====================================================

void processSystem(float temperature, int gas)
{
    currentTemperature = temperature;
    currentGas = gas;

    // DETECTION

    bool fireDetected = false;
    bool gasDetected = false;

    if (temperature >= FIRE_DETECTED)
    {
        fireDetected = true;
    }

    if (gas >= GAS_DETECTED)
    {
        gasDetected = true;
    }

    // UPDATE STATUS

    updateFireStatus(temperature);
    updateGasStatus(gas);

    // SERIAL HEADER

    Serial.println();
    Serial.println();
    Serial.println("================================================");
    Serial.println("          REAL-TIME SAFETY MONITOR");
    Serial.println("================================================");

    Serial.println();

    Serial.print("Temperature Value : ");
    Serial.print(temperature, 1);
    Serial.println(" C");

    Serial.print("Gas Value         : ");
    Serial.println(gas);

    Serial.println("-----------------------------------------------");

    printFireStage(temperature);
    printGasStage(gas);

    Serial.println("-----------------------------------------------");

    // FIRE + GAS

    if (fireDetected && gasDetected)
    {
        setEmergency();

        fanON();

        systemStatus = "EMERGENCY";

        Serial.println("SYSTEM STATUS     : EMERGENCY MODE");
        Serial.println("FIRE STATUS       : FIRE DETECTED");
        Serial.println("GAS STATUS        : GAS DETECTED");
        Serial.println("SPRINKLER         : ON");
        Serial.println("EXHAUST FAN       : ON");
        Serial.println("BUZZER            : ON");
        Serial.println("RED LED           : ON");
        Serial.println("ACTION            : IMMEDIATE SAFETY CONTROL");

        sendBlynkAlerts(
            temperature,
            gas,
            fireDetected,
            gasDetected
        );

        showValuesOnLCD(temperature, gas);

        runFanFor(2500);

        lcd.clear();

        lcd.setCursor(0, 0);
        lcd.print("EMERGENCY!");

        lcd.setCursor(0, 1);
        lcd.print("FIRE + GAS");

        runFanFor(2500);
    }

    // FIRE ONLY

    else if (fireDetected)
    {
        setEmergency();

        fanOFF();

        systemStatus = "FIRE ALERT";

        Serial.println("SYSTEM STATUS     : FIRE ALERT");
        Serial.println("FIRE STATUS       : FIRE DETECTED");
        Serial.println("GAS STATUS        : NORMAL");
        Serial.println("SPRINKLER         : ON");
        Serial.println("EXHAUST FAN       : OFF");
        Serial.println("BUZZER            : ON");
        Serial.println("RED LED           : ON");

        sendBlynkAlerts(
            temperature,
            gas,
            fireDetected,
            gasDetected
        );

        showValuesOnLCD(temperature, gas);

        delay(2500);

        lcd.clear();

        lcd.setCursor(0, 0);
        lcd.print("FIRE DETECTED!");

        lcd.setCursor(0, 1);
        lcd.print("SPRINKLER ON");

        delay(2500);
    }

    // GAS ONLY

    else if (gasDetected)
    {
        setEmergency();

        fanON();

        systemStatus = "GAS ALERT";

        Serial.println("SYSTEM STATUS     : GAS ALERT");
        Serial.println("FIRE STATUS       : NORMAL");
        Serial.println("GAS STATUS        : GAS DETECTED");
        Serial.println("SPRINKLER         : OFF");
        Serial.println("EXHAUST FAN       : ON");
        Serial.println("BUZZER            : ON");
        Serial.println("RED LED           : ON");

        sendBlynkAlerts(
            temperature,
            gas,
            fireDetected,
            gasDetected
        );

        showValuesOnLCD(temperature, gas);

        runFanFor(2500);

        lcd.clear();

        lcd.setCursor(0, 0);
        lcd.print("GAS DETECTED!");

        lcd.setCursor(0, 1);
        lcd.print("FAN + BUZZER ON");

        runFanFor(2500);
    }

    // WARNING

    else if (
        temperature >= FIRE_SAFE ||
        gas >= GAS_NORMAL
    )
    {
        setWarning();

        bool gasWarning = false;

        if (gas >= GAS_NORMAL)
        {
            fanON();
            gasWarning = true;
        }
        else
        {
            fanOFF();
        }

        systemStatus = "WARNING";

        Serial.println("SYSTEM STATUS     : WARNING");
        Serial.println("ACTION            : MONITORING REQUIRED");
        Serial.println("YELLOW LED        : ON");

        if (gasWarning)
        {
            Serial.println("EXHAUST FAN       : ON");
        }
        else
        {
            Serial.println("EXHAUST FAN       : OFF");
        }

        showValuesOnLCD(temperature, gas);

        if (gasWarning)
        {
            runFanFor(2500);
        }
        else
        {
            delay(2500);
        }

        lcd.clear();

        // FIRE WARNING

        if (temperature >= FIRE_WARNING)
        {
            lcd.setCursor(0, 0);
            lcd.print("FIRE WARNING");

            lcd.setCursor(0, 1);
            lcd.print("MONITOR TEMP");
        }

        // GAS HIGH

        else if (gas >= GAS_WARNING)
        {
            lcd.setCursor(0, 0);
            lcd.print("GAS HIGH");

            lcd.setCursor(0, 1);
            lcd.print("FAN ON");
        }

        // GENERAL WARNING

        else
        {
            lcd.setCursor(0, 0);
            lcd.print("WARNING");

            lcd.setCursor(0, 1);
            lcd.print("MONITOR SYSTEM");
        }

        if (gasWarning)
        {
            runFanFor(2500);
        }
        else
        {
            delay(2500);
        }
    }

    // NORMAL

    else
    {
        setNormal();

        fanOFF();

        systemStatus = "NORMAL";

        Serial.println("SYSTEM STATUS     : NORMAL");
        Serial.println("ACTION            : NO ACTION REQUIRED");
        Serial.println("GREEN LED         : ON");
        Serial.println("EXHAUST FAN       : OFF");

        showValuesOnLCD(temperature, gas);

        delay(2500);

        lcd.clear();

        lcd.setCursor(0, 0);
        lcd.print("TEMP: SAFE");

        lcd.setCursor(0, 1);
        lcd.print("GAS: NORMAL");

        delay(2500);
    }

    // SEND DATA TO BLYNK

    sendDataToBlynk();

    Serial.println("================================================");
}
// =====================================================
// UPDATE FIRE STATUS
// =====================================================

void updateFireStatus(float temperature)
{
    if (temperature >= FIRE_DETECTED)
    {
        fireStatus = "FIRE DETECTED";
    }
    else if (temperature >= FIRE_WARNING)
    {
        fireStatus = "FIRE WARNING";
    }
    else if (temperature >= FIRE_SAFE)
    {
        fireStatus = "WARNING";
    }
    else
    {
        fireStatus = "SAFE";
    }
}

// =====================================================
// UPDATE GAS STATUS
// =====================================================

void updateGasStatus(int gas)
{
    if (gas >= GAS_DETECTED)
    {
        gasStatus = "GAS DETECTED";
    }
    else if (gas >= GAS_WARNING)
    {
        gasStatus = "HIGH";
    }
    else if (gas >= GAS_NORMAL)
    {
        gasStatus = "WARNING";
    }
    else
    {
        gasStatus = "NORMAL";
    }
}

// =====================================================
// BLYNK DATA
// =====================================================

void sendDataToBlynk()
{
    if (Blynk.connected())
    {
        // Sensor values

        Blynk.virtualWrite(V0, currentTemperature);
        Blynk.virtualWrite(V1, currentGas);

        // Status

        Blynk.virtualWrite(V2, fireStatus);
        Blynk.virtualWrite(V3, gasStatus);
        Blynk.virtualWrite(V4, systemStatus);

        // Actuators

        Blynk.virtualWrite(V5, sprinklerStatus);
        Blynk.virtualWrite(V6, fanStatus);
        Blynk.virtualWrite(V7, buzzerStatus);

        // LEDs

        Blynk.virtualWrite(V8, greenStatus);
        Blynk.virtualWrite(V9, yellowStatus);
        Blynk.virtualWrite(V10, redStatus);
    }
}

// =====================================================
// BLYNK ALERT SYSTEM
// =====================================================

void sendBlynkAlerts(
    float temperature,
    int gas,
    bool fireDetected,
    bool gasDetected
)
{
    // FIRE ALERT

    if (fireDetected && !fireAlertSent)
    {
        if (Blynk.connected())
        {
            Blynk.logEvent(
                "fire_detected",
                String("Fire detected! Temperature: ") +
                String(temperature, 1) +
                " C"
            );
        }

        fireAlertSent = true;
    }

    // GAS ALERT

    if (gasDetected && !gasAlertSent)
    {
        if (Blynk.connected())
        {
            Blynk.logEvent(
                "gas_detected",
                String("Gas detected! Gas level: ") +
                String(gas)
            );
        }

        gasAlertSent = true;
    }

    // EMERGENCY ALERT

    if (
        fireDetected &&
        gasDetected &&
        !emergencyAlertSent
    )
    {
        if (Blynk.connected())
        {
            Blynk.logEvent(
                "emergency_mode",
                String("EMERGENCY! Fire + Gas detected. T: ") +
                String(temperature, 1) +
                " C, Gas: " +
                String(gas)
            );
        }

        emergencyAlertSent = true;
    }

    // RESET FIRE ALERT

    if (!fireDetected)
    {
        fireAlertSent = false;
    }

    // RESET GAS ALERT

    if (!gasDetected)
    {
        gasAlertSent = false;
    }

    // RESET EMERGENCY ALERT

    if (!(fireDetected && gasDetected))
    {
        emergencyAlertSent = false;
    }
}

// =====================================================
// LCD VALUES
// =====================================================

void showValuesOnLCD(
    float temperature,
    int gas
)
{
    lcd.clear();

    lcd.setCursor(0, 0);

    lcd.print("T:");
    lcd.print(temperature, 1);
    lcd.print((char)223);
    lcd.print("C");

    lcd.setCursor(0, 1);

    lcd.print("GAS:");
    lcd.print(gas);
}

// =====================================================
// FIRE STAGE
// =====================================================

void printFireStage(float temperature)
{
    Serial.print("Fire Stage        : ");

    if (temperature < FIRE_SAFE)
    {
        Serial.println("SAFE");
    }
    else if (temperature < FIRE_WARNING)
    {
        Serial.println("WARNING");
    }
    else if (temperature < FIRE_DETECTED)
    {
        Serial.println("FIRE WARNING");
    }
    else
    {
        Serial.println("FIRE DETECTED");
    }
}

// =====================================================
// GAS STAGE
// =====================================================

void printGasStage(int gas)
{
    Serial.print("Gas Stage         : ");

    if (gas < GAS_NORMAL)
    {
        Serial.println("NORMAL");
    }
    else if (gas < GAS_WARNING)
    {
        Serial.println("WARNING");
    }
    else if (gas < GAS_DETECTED)
    {
        Serial.println("HIGH");
    }
    else
    {
        Serial.println("GAS DETECTED");
    }
}

// =====================================================
// NORMAL OUTPUT
// =====================================================

void setNormal()
{
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(LED_YELLOW, LOW);
    digitalWrite(LED_RED, LOW);

    digitalWrite(BUZZER_PIN, LOW);

    sprinklerServo.write(0);

    fanOFF();

    systemStatus = "NORMAL";

    sprinklerStatus = 0;
    buzzerStatus = 0;

    greenStatus = 1;
    yellowStatus = 0;
    redStatus = 0;
}

// =====================================================
// WARNING OUTPUT
// =====================================================

void setWarning()
{
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_YELLOW, HIGH);
    digitalWrite(LED_RED, LOW);

    digitalWrite(BUZZER_PIN, LOW);

    sprinklerServo.write(0);

    systemStatus = "WARNING";

    sprinklerStatus = 0;
    buzzerStatus = 0;

    greenStatus = 0;
    yellowStatus = 1;
    redStatus = 0;
}

// =====================================================
// EMERGENCY OUTPUT
// =====================================================

void setEmergency()
{
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_YELLOW, LOW);
    digitalWrite(LED_RED, HIGH);

    digitalWrite(BUZZER_PIN, HIGH);

    sprinklerServo.write(90);

    systemStatus = "EMERGENCY";

    sprinklerStatus = 1;
    buzzerStatus = 1;

    greenStatus = 0;
    yellowStatus = 0;
    redStatus = 1;
}

// =====================================================
// FAN ON
// =====================================================

void fanON()
{
    digitalWrite(FAN_DIR, HIGH);

    // A4988 ENABLE is active LOW

    digitalWrite(FAN_EN, LOW);

    fanStatus = 1;
}

// =====================================================
// FAN OFF
// =====================================================

void fanOFF()
{
    // Disable A4988

    digitalWrite(FAN_EN, HIGH);

    digitalWrite(FAN_STEP, LOW);

    fanStatus = 0;
}

// =====================================================
// ROTATE FAN
// =====================================================

void runFanFor(unsigned long duration)
{
    unsigned long startTime = millis();

    while (millis() - startTime < duration)
    {
        // Keep Blynk alive

        if (wifiConnected && Blynk.connected())
        {
            Blynk.run();
        }

        timer.run();

        if (digitalRead(FAN_EN) == LOW)
        {
            digitalWrite(FAN_STEP, HIGH);

            delayMicroseconds(1000);

            digitalWrite(FAN_STEP, LOW);

            delayMicroseconds(1000);
        }
        else
        {
            delay(1);
        }
    }
}