const int IR1 = 10;
const int IR2 = 11;

const int ledPins[] = {3, 4, 5, 6, 7, 8, 9};

const int TOTAL_LEDS = 7;

const unsigned long LED_DELAY = 300;
const unsigned long DEBOUNCE_TIME = 50;

// Vehicle counters
unsigned long carsEntered = 0;
unsigned long carsExited = 0;
long carsOnRoad = 0;

// Sensor debounce variables
int rawS1 = HIGH;
int rawS2 = HIGH;

int stableS1 = HIGH;
int stableS2 = HIGH;

unsigned long changeTimeS1 = 0;
unsigned long changeTimeS2 = 0;

// LED sequence variables
bool targetLights = false;
int sequenceIndex = 0;

unsigned long previousLEDTime = 0;

bool lightsOn = false;
int activeLEDs = 0;

bool sequenceRunning = false;

// Send JSON data to HTML dashboard
void sendStatus(const char* eventName) {

  Serial.print("{\"event\":\"");
  Serial.print(eventName);

  Serial.print("\",\"sensor1\":");
  Serial.print(stableS1 == LOW ? "true" : "false");

  Serial.print(",\"sensor2\":");
  Serial.print(stableS2 == LOW ? "true" : "false");

  Serial.print(",\"lights\":");
  Serial.print(lightsOn ? "true" : "false");

  Serial.print(",\"leds\":");
  Serial.print(activeLEDs);

  Serial.print(",\"carsEntered\":");
  Serial.print(carsEntered);

  Serial.print(",\"carsExited\":");
  Serial.print(carsExited);

  Serial.print(",\"carsOnRoad\":");
  Serial.print(carsOnRoad);

  Serial.print(",\"ledStates\":[");

  for (int i = 0; i < TOTAL_LEDS; i++) {

    Serial.print(
      digitalRead(ledPins[i]) == HIGH ? "1" : "0"
    );

    if (i < TOTAL_LEDS - 1) {
      Serial.print(",");
    }
  }

  Serial.println("]}");
}

// Check sensors and detect new vehicles
void checkSensors() {

  unsigned long now = millis();

  int reading1 = digitalRead(IR1);
  int reading2 = digitalRead(IR2);

  // Sensor 1 debounce
  if (reading1 != rawS1) {
    rawS1 = reading1;
    changeTimeS1 = now;
  }

  if (rawS1 != stableS1 &&
      now - changeTimeS1 >= DEBOUNCE_TIME) {

    stableS1 = rawS1;

    // Vehicle entering
    if (stableS1 == LOW) {

      carsEntered++;
      carsOnRoad++;

      sendStatus("VEHICLE_ENTERED");
    }
  }

  // Sensor 2 debounce
  if (reading2 != rawS2) {
    rawS2 = reading2;
    changeTimeS2 = now;
  }

  if (rawS2 != stableS2 &&
      now - changeTimeS2 >= DEBOUNCE_TIME) {

    stableS2 = rawS2;

    // Vehicle exiting
    if (stableS2 == LOW) {

      carsExited++;

      if (carsOnRoad > 0) {
        carsOnRoad--;
      }

      sendStatus("VEHICLE_EXITED");
    }
  }
}

// Control LED sequence according to vehicle count
void controlLights() {

  bool requiredState = (carsOnRoad > 0);

  // Change sequence direction when required
  if (requiredState != targetLights) {

    targetLights = requiredState;
    sequenceIndex = 0;
    sequenceRunning = true;

    previousLEDTime = millis();

    sendStatus(
      targetLights ?
      "LED_SEQUENCE_ON" :
      "LED_SEQUENCE_OFF"
    );
  }

  // No sequence required
  if (!sequenceRunning) {
    return;
  }

  if (millis() - previousLEDTime < LED_DELAY) {
    return;
  }

  previousLEDTime = millis();

  // Turn ON or OFF one LED at a time
  digitalWrite(
    ledPins[sequenceIndex],
    targetLights ? HIGH : LOW
  );

  sequenceIndex++;

  // Calculate actual number of active LEDs
  activeLEDs = 0;

  for (int i = 0; i < TOTAL_LEDS; i++) {

    if (digitalRead(ledPins[i]) == HIGH) {
      activeLEDs++;
    }
  }

  lightsOn = (activeLEDs > 0);

  sendStatus(
    targetLights ?
    "LED_SEQUENCE_ON" :
    "LED_SEQUENCE_OFF"
  );

  // Sequence completed
  if (sequenceIndex >= TOTAL_LEDS) {

    sequenceRunning = false;

    lightsOn = targetLights;
    activeLEDs = targetLights ? TOTAL_LEDS : 0;

    sendStatus(
      targetLights ?
      "ALL_LEDS_ON" :
      "ALL_LEDS_OFF"
    );
  }
}

void setup() {

  Serial.begin(9600);

  pinMode(IR1, INPUT_PULLUP);
  pinMode(IR2, INPUT_PULLUP);

  for (int i = 0; i < TOTAL_LEDS; i++) {

    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }

  // Initialize sensor readings
  rawS1 = digitalRead(IR1);
  rawS2 = digitalRead(IR2);

  stableS1 = rawS1;
  stableS2 = rawS2;

  changeTimeS1 = millis();
  changeTimeS2 = millis();

  sendStatus("SYSTEM_READY");
}

void loop() {

  // Continuously monitor both sensors
  checkSensors();

  // Control sequential LED lighting
  controlLights();

  // Regular dashboard updates
  static unsigned long lastUpdate = 0;

  if (millis() - lastUpdate >= 200) {

    lastUpdate = millis();

    sendStatus("LIVE_UPDATE");
  }
}
