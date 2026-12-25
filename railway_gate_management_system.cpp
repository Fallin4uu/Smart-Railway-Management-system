//Project is done on TinkerCad and the Hardware is then done and Arduino IDE is used to input the code into Arduino
//Since, TinkerCad does not have IR sensor that's why PIR sensor is used as a substitute for it

#include <Arduino.h>
#include <Servo.h>

#define IR1_PIN 2          // IR sensor 1 digital input pin (train approaching)
#define IR2_PIN 3          // IR sensor 2 digital input pin (train leaving)
#define TRIG_PIN 4         // Ultrasonic sensor trigger pin
#define ECHO_PIN 5         // Ultrasonic sensor echo pin
#define RED_LED_PIN 6      // Red LED pin
#define YELLOW_LED_PIN 7   // Yellow LED pin
#define GREEN_LED_PIN 8    // Green LED pin
#define EMERGENCY_LED_PIN 9 // Emergency red LED pin for stuck vehicle
#define SERVO_PIN 10       // Gate servo signal pin

// PIR sensors (TinkerCad) give HIGH when they detect something.
// Most real IR obstacle modules give LOW instead: change this to LOW for those.
#define SENSOR_ACTIVE HIGH

#define GATE_OPEN_ANGLE 0
#define GATE_CLOSED_ANGLE 90
#define STUCK_DISTANCE_CM 20

const unsigned long WARNING_TIME = 5000;  // yellow light before the gate closes
const unsigned long CLEAR_TIME = 1000;    // the exit sensor must be clear this long: covers gaps between wagons
const unsigned long STUCK_TIME = 8000;    // a vehicle on the track longer than this is an emergency

enum GateState { GATE_OPEN, GATE_WARNING, GATE_CLOSED };

Servo gateServo;
GateState state = GATE_OPEN;

unsigned long warningStartTime = 0;
unsigned long exitLastSeenTime = 0;
unsigned long vehicleStuckStartTime = 0;
bool exitSeen = false;       // the train has reached the exit sensor
bool vehicleStuck = false;

void setState(GateState next);
void updateGate();
void checkStuckVehicle();
long readUltrasonicDistance();

void setup() {
  Serial.begin(9600);

  pinMode(IR1_PIN, INPUT);
  pinMode(IR2_PIN, INPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(YELLOW_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(EMERGENCY_LED_PIN, OUTPUT);

  digitalWrite(EMERGENCY_LED_PIN, LOW);
  gateServo.attach(SERVO_PIN);
  setState(GATE_OPEN);
}

// loop() never uses delay(), so the train sensors and the stuck-vehicle check keep working at all times.
void loop() {
  updateGate();
  checkStuckVehicle();
}

// Sets the lights and the gate for a state
void setState(GateState next) {
  state = next;
  digitalWrite(GREEN_LED_PIN, next == GATE_OPEN ? HIGH : LOW);
  digitalWrite(YELLOW_LED_PIN, next == GATE_WARNING ? HIGH : LOW);
  digitalWrite(RED_LED_PIN, next == GATE_CLOSED ? HIGH : LOW);
  gateServo.write(next == GATE_CLOSED ? GATE_CLOSED_ANGLE : GATE_OPEN_ANGLE);

  if (next == GATE_OPEN) {
    exitSeen = false;
    Serial.println("Gate open");
  } else if (next == GATE_WARNING) {
    Serial.println("Train approaching");
  } else {
    Serial.println("Gate closed");
  }
}

void updateGate() {
  bool approaching = digitalRead(IR1_PIN) == SENSOR_ACTIVE;
  bool atExit = digitalRead(IR2_PIN) == SENSOR_ACTIVE;

  if (state == GATE_OPEN) {
    if (approaching) {
      warningStartTime = millis();
      setState(GATE_WARNING);
    }
    return;
  }

  if (atExit) {
    exitSeen = true;
    exitLastSeenTime = millis();
  }

  // Open only after the whole train has left: it reached the exit sensor, that sensor
  // has been clear for a moment, and nothing else is approaching.
  if (exitSeen && !atExit && !approaching && millis() - exitLastSeenTime >= CLEAR_TIME) {
    setState(GATE_OPEN);
    return;
  }

  if (state == GATE_WARNING && millis() - warningStartTime >= WARNING_TIME) {
    setState(GATE_CLOSED);
  }
}

// Turns on the emergency light when a vehicle stays on the track too long
void checkStuckVehicle() {
  long distance = readUltrasonicDistance();
  if (distance > 0 && distance < STUCK_DISTANCE_CM) {
    if (!vehicleStuck) {
      vehicleStuckStartTime = millis();
      vehicleStuck = true;
    } else if (millis() - vehicleStuckStartTime >= STUCK_TIME) {
      digitalWrite(EMERGENCY_LED_PIN, HIGH);
      // Optionally stop train here
    }
  } else {
    vehicleStuck = false;
    digitalWrite(EMERGENCY_LED_PIN, LOW);
  }
}

// Distance in cm, or 0 when nothing is in range
long readUltrasonicDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Give up after 25 ms (about 4 m). Without a limit, a missing echo blocks everything for a full second.
  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 25000);
  return duration * 0.034 / 2;
}
