//Project is done on TinkerCad and the Hardware is then done and Arduino IDE is used to input the code into Arduino
//Since, TinkerCad does not have IR sensor that's why PIR sensor is used as a substitute for it

#include <Servo.h>

#define IR1_PIN 2          // IR sensor 1 digital input pin
#define IR2_PIN 3          // IR sensor 2 digital input pin
#define TRIG_PIN 4         // Ultrasonic sensor trigger pin
#define ECHO_PIN 5         // Ultrasonic sensor echo pin
#define RED_LED_PIN 6      // Red LED pin
#define YELLOW_LED_PIN 7   // Yellow LED pin
#define GREEN_LED_PIN 8    // Green LED pin
#define EMERGENCY_LED_PIN 9 // Emergency red LED pin for stuck vehicle

Servo gateServo;

unsigned long vehicleStuckStartTime = 0;
bool vehicleStuck = false;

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

  gateServo.attach(10);  // Attach servo signal pin to digital pin 10
  gateServo.write(0);    // Start with gate open (0 degrees)
  
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(YELLOW_LED_PIN, LOW);
  digitalWrite(GREEN_LED_PIN, HIGH); // Green LED on initially
  digitalWrite(EMERGENCY_LED_PIN, LOW);
}

void loop() {
  // Check train passing IR1 (approach)
  if (digitalRead(IR1_PIN) == HIGH) {
    digitalWrite(GREEN_LED_PIN, LOW);
    digitalWrite(YELLOW_LED_PIN, HIGH);  // Yellow on for 5 seconds
    delay(5000);

    digitalWrite(YELLOW_LED_PIN, LOW);
    digitalWrite(RED_LED_PIN, HIGH);     // Red on and close gate
    gateServo.write(90);  // Close gate by moving servo to 90 degrees
  }

  // Check train passing IR2 (passed)
  if (digitalRead(IR2_PIN) == HIGH) {
    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(GREEN_LED_PIN, HIGH);   // Green on and open gate
    gateServo.write(0);   // Open gate (0 degrees)
  }

  // Check for vehicle stuck on track using ultrasonic sensor
  long distance = readUltrasonicDistance();
  if (distance > 0 && distance < 20) {  // Vehicle detected closer than 20 cm
    if (!vehicleStuck) {
      vehicleStuckStartTime = millis();
      vehicleStuck = true;
    } else if (millis() - vehicleStuckStartTime >= 8000) {  // More than 8 seconds
      digitalWrite(EMERGENCY_LED_PIN, HIGH);  // Turn on emergency red light
      // Optionally stop train here
    }
  } else {
    vehicleStuck = false;
    digitalWrite(EMERGENCY_LED_PIN, LOW);  // Turn off emergency light
  }
}

long readUltrasonicDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  
  long duration = pulseIn(ECHO_PIN, HIGH);
  long distance = duration * 0.034 / 2;  // distance in cm
  
  return distance;
}

