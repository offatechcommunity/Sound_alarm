/*
 * Project 12: Security Alarm System
 * Level: MEDIUM
 * 
 * Components: Infrared sensor receiver, Motion sensor, Active buzzer, RGB LED,
 * Key switch module
 * Skills: Security logic, sensor fusion
 * 
 * Description: Create a home security system with motion detection, manual
 * arming/disarming, and alarm states.
 * Learning Goals: Security systems, state management, sensor combination
 * 
 * Connections:
 * Motion Sensor -> Pin 13
 * IR Receiver -> Pin 2
 * Key Switch -> Pin 10 (ARM/DISARM)
 * Active Buzzer -> Pin 9
 * RGB LED R -> Pin 3 (PWM)
 * RGB LED G -> Pin 5 (PWM)
 * RGB LED B -> Pin 6 (PWM)
 * All VCC -> 5V, All GND -> GND
 */

// Pin definitions
#define MOTION_SENSOR 13
#define IR_RECEIVER 2
#define KEY_SWITCH 10
#define ACTIVE_BUZZER 9
#define RGB_LED_R 3
#define RGB_LED_G 5
#define RGB_LED_B 6

// System states
enum SecurityState {
  DISARMED,
  ARMING,
  ARMED,
  TRIGGERED,
  ALARM
};

SecurityState currentState = DISARMED;
String stateNames[] = {"DISARMED", "ARMING", "ARMED", "TRIGGERED", "ALARM"};

// Timing variables
unsigned long armingStartTime = 0;
unsigned long armingDelay = 10000;      // 10 seconds to arm
unsigned long triggerTime = 0;
unsigned long entryDelay = 15000;       // 15 seconds entry delay
unsigned long alarmDuration = 60000;    // 1 minute alarm duration

// Sensor states
bool motionDetected = false;
bool irBeamBroken = false;
bool lastMotionState = false;
bool lastIRState = false;
bool keyPressed = false;
bool lastKeyState = HIGH;

// Security configuration
bool motionSensorEnabled = true;
bool irSensorEnabled = true;
bool silientMode = false;
bool entryDelayEnabled = true;

// Statistics and logging
int totalArms = 0;
int totalDisarms = 0;
int totalTriggers = 0;
int motionDetections = 0;
int irBreaks = 0;
int falseAlarms = 0;
unsigned long totalArmedTime = 0;
unsigned long lastArmTime = 0;

// Alert patterns
unsigned long lastStatusBlink = 0;
unsigned long lastAlarmSound = 0;
bool statusLEDState = false;

void setup() {
  Serial.begin(9600);
  Serial.println("=== Security Alarm System ===");
  
  // Initialize pins
  pinMode(MOTION_SENSOR, INPUT);
  pinMode(IR_RECEIVER, INPUT);
  pinMode(KEY_SWITCH, INPUT_PULLUP);
  pinMode(ACTIVE_BUZZER, OUTPUT);
  pinMode(RGB_LED_R, OUTPUT);
  pinMode(RGB_LED_G, OUTPUT);
  pinMode(RGB_LED_B, OUTPUT);
  
  // Turn off outputs initially
  digitalWrite(ACTIVE_BUZZER, LOW);
  setStatusColor(0, 0, 0);
  
  Serial.println("Home Security System Initializing...");
  Serial.println("Features:");
  Serial.println("- Motion detection");
  Serial.println("- IR beam break detection");
  Serial.println("- Arming/disarming with key switch");
  Serial.println("- Entry delay");
  Serial.println("- Multiple security zones");
  Serial.println();
  
  // Initial system check
  performSystemCheck();
  
  Serial.println("Security Status Log:");
  Serial.println("Time | State     | Motion | IR | Triggers | Arms | Status");
  Serial.println("-----|-----------|--------|----|----------|------|--------");
  
  // Start in disarmed state
  changeState(DISARMED);
}

void loop() {
  unsigned long currentTime = millis();
  
  // Read all sensors
  readSensors();
  
  // Handle key switch for arming/disarming
  handleKeySwitch();
  
  // Main security state machine
  handleSecurityStateMachine(currentTime);
  
  // Update visual status indicators
  updateStatusDisplay(currentTime);
  
  // Display system status
  displaySystemStatus();
  
  delay(100);  // System update rate
}

// Function to perform initial system check
void performSystemCheck() {
  Serial.println("Performing system self-test...");
  
  // Test LED colors
  Serial.println("Testing status LEDs...");
  setStatusColor(255, 0, 0);    // Red
  delay(500);
  setStatusColor(255, 255, 0);  // Yellow
  delay(500);
  setStatusColor(0, 255, 0);    // Green
  delay(500);
  setStatusColor(0, 0, 0);      // Off
  
  // Test buzzer
  Serial.println("Testing alarm buzzer...");
  for(int i = 0; i < 3; i++) {
    digitalWrite(ACTIVE_BUZZER, HIGH);
    delay(200);
    digitalWrite(ACTIVE_BUZZER, LOW);
    delay(200);
  }
  
  // Test sensors
  Serial.println("Testing sensors...");
  Serial.print("Motion sensor: ");
  Serial.println(digitalRead(MOTION_SENSOR) ? "TRIGGERED" : "CLEAR");
  Serial.print("IR sensor: ");
  Serial.println(digitalRead(IR_RECEIVER) ? "CLEAR" : "BROKEN");
  Serial.print("Key switch: ");
  Serial.println(digitalRead(KEY_SWITCH) ? "RELEASED" : "PRESSED");
  
  Serial.println("System check complete. Ready for operation.");
  Serial.println();
}

// Function to read all sensors
void readSensors() {
  // Read motion sensor
  bool currentMotionState = digitalRead(MOTION_SENSOR);
  if (currentMotionState != lastMotionState) {
    if (currentMotionState) {
      motionDetected = true;
      motionDetections++;
      Serial.println(">>> Motion detected!");
    }
    lastMotionState = currentMotionState;
  } else if (!currentMotionState) {
    motionDetected = false;
  }
  
  // Read IR sensor (normally HIGH, LOW when beam broken)
  bool currentIRState = digitalRead(IR_RECEIVER);
  if (currentIRState != lastIRState) {
    if (!currentIRState) {
      irBeamBroken = true;
      irBreaks++;
      Serial.println(">>> IR beam broken!");
    }
    lastIRState = currentIRState;
  } else if (currentIRState) {
    irBeamBroken = false;
  }
}

// Function to handle key switch for arming/disarming
void handleKeySwitch() {
  bool currentKeyState = digitalRead(KEY_SWITCH);
  
  if (currentKeyState != lastKeyState && currentKeyState == LOW) {
    // Key pressed
    keyPressed = true;
    
    if (currentState == DISARMED) {
      // Start arming sequence
      Serial.println("*** ARMING SYSTEM ***");
      changeState(ARMING);
    } else if (currentState == ARMED || currentState == TRIGGERED || currentState == ALARM) {
      // Disarm system
      Serial.println("*** DISARMING SYSTEM ***");
      changeState(DISARMED);
    } else if (currentState == ARMING) {
      // Cancel arming
      Serial.println("*** ARMING CANCELLED ***");
      changeState(DISARMED);
    }
  }
  
  lastKeyState = currentKeyState;
  keyPressed = false;
}

// Function to handle main security state machine
void handleSecurityStateMachine(unsigned long currentTime) {
  switch(currentState) {
    case DISARMED:
      // System is disarmed - no security monitoring
      break;
      
    case ARMING:
      // Arming countdown
      if (currentTime - armingStartTime >= armingDelay) {
        Serial.println("*** SYSTEM ARMED ***");
        changeState(ARMED);
      } else {
        // Check for motion during arming (should exit area)
        if (motionDetected || irBeamBroken) {
          Serial.println("*** WARNING: Movement during arming! ***");
          playWarningSound();
        }
      }
      break;
      
    case ARMED:
      // System is armed - monitor for intrusions
      if ((motionSensorEnabled && motionDetected) || 
          (irSensorEnabled && irBeamBroken)) {
        Serial.println("*** INTRUSION DETECTED! ***");
        changeState(TRIGGERED);
      }
      break;
      
    case TRIGGERED:
      // Intrusion detected - entry delay active
      if (entryDelayEnabled) {
        if (currentTime - triggerTime >= entryDelay) {
          Serial.println("*** ENTRY DELAY EXPIRED - ALARM ACTIVATED ***");
          changeState(ALARM);
        }
      } else {
        // No entry delay - immediate alarm
        changeState(ALARM);
      }
      break;
      
    case ALARM:
      // Full alarm state
      if (currentTime - triggerTime >= alarmDuration) {
        Serial.println("*** ALARM TIMEOUT - RETURNING TO ARMED STATE ***");
        changeState(ARMED);
      }
      break;
  }
}

// Function to change security state
void changeState(SecurityState newState) {
  SecurityState oldState = currentState;
  currentState = newState;
  unsigned long currentTime = millis();
  
  Serial.print("State change: ");
  Serial.print(stateNames[oldState]);
  Serial.print(" -> ");
  Serial.println(stateNames[newState]);
  
  // Handle state entry actions
  switch(newState) {
    case DISARMED:
      totalDisarms++;
      if (oldState == ARMED && lastArmTime > 0) {
        totalArmedTime += (currentTime - lastArmTime);
      }
      playDisarmSound();
      break;
      
    case ARMING:
      armingStartTime = currentTime;
      playArmingSound();
      break;
      
    case ARMED:
      totalArms++;
      lastArmTime = currentTime;
      playArmSound();
      break;
      
    case TRIGGERED:
      totalTriggers++;
      triggerTime = currentTime;
      playTriggerSound();
      break;
      
    case ALARM:
      playAlarmSound();
      break;
  }
}

// Function to update status display
void updateStatusDisplay(unsigned long currentTime) {
  // Status LED colors based on state
  switch(currentState) {
    case DISARMED:
      setStatusColor(0, 255, 0);  // Green - safe
      break;
      
    case ARMING:
      // Blinking yellow during arming countdown
      if (currentTime - lastStatusBlink > 500) {
        statusLEDState = !statusLEDState;
        setStatusColor(statusLEDState ? 255 : 0, statusLEDState ? 255 : 0, 0);
        lastStatusBlink = currentTime;
      }
      break;
      
    case ARMED:
      setStatusColor(0, 0, 255);  // Blue - armed
      break;
      
    case TRIGGERED:
      // Blinking red during entry delay
      if (currentTime - lastStatusBlink > 250) {
        statusLEDState = !statusLEDState;
        setStatusColor(statusLEDState ? 255 : 0, 0, 0);
        lastStatusBlink = currentTime;
      }
      break;
      
    case ALARM:
      // Fast blinking red during alarm
      if (currentTime - lastStatusBlink > 100) {
        statusLEDState = !statusLEDState;
        setStatusColor(statusLEDState ? 255 : 0, 0, 0);
        lastStatusBlink = currentTime;
      }
      break;
  }
}

// Function to set status LED color
void setStatusColor(int red, int green, int blue) {
  analogWrite(RGB_LED_R, red);
  analogWrite(RGB_LED_G, green);
  analogWrite(RGB_LED_B, blue);
}

// Audio feedback functions
void playArmingSound() {
  // Ascending beeps during arming
  for(int i = 0; i < 3; i++) {
    tone(ACTIVE_BUZZER, 800 + (i * 200), 200);
    delay(300);
  }
  noTone(ACTIVE_BUZZER);
}

void playArmSound() {
  // Two confirmation beeps
  tone(ACTIVE_BUZZER, 1000, 300);
  delay(400);
  tone(ACTIVE_BUZZER, 1200, 300);
  delay(400);
  noTone(ACTIVE_BUZZER);
}

void playDisarmSound() {
  // Descending beeps
  for(int i = 2; i >= 0; i--) {
    tone(ACTIVE_BUZZER, 800 + (i * 200), 200);
    delay(300);
  }
  noTone(ACTIVE_BUZZER);
}

void playTriggerSound() {
  // Warning beeps during entry delay
  for(int i = 0; i < 5; i++) {
    tone(ACTIVE_BUZZER, 1500, 100);
    delay(200);
  }
  noTone(ACTIVE_BUZZER);
}

void playWarningSound() {
  // Single warning beep
  tone(ACTIVE_BUZZER, 1000, 500);
  delay(600);
  noTone(ACTIVE_BUZZER);
}

void playAlarmSound() {
  if (!silientMode) {
    // Continuous alarm pattern
    static unsigned long lastAlarmBeep = 0;
    if (millis() - lastAlarmBeep > 500) {
      tone(ACTIVE_BUZZER, 2000, 400);
      lastAlarmBeep = millis();
    }
  }
}

// Function to display system status
void displaySystemStatus() {
  static unsigned long lastDisplay = 0;
  
  if (millis() - lastDisplay >= 3000) {  // Update every 3 seconds
    // Runtime in minutes
    unsigned long runtime = millis() / 60000;
    if (runtime < 10) Serial.print(" ");
    Serial.print(runtime);
    Serial.print("m | ");
    
    // Current state
    Serial.print(stateNames[currentState]);
    for(int i = stateNames[currentState].length(); i < 9; i++) {
      Serial.print(" ");
    }
    Serial.print(" | ");
    
    // Motion status
    Serial.print(motionDetected ? "DETECT" : "CLEAR ");
    Serial.print(" | ");
    
    // IR status  
    Serial.print(irBeamBroken ? "BRK" : "OK ");
    Serial.print(" | ");
    
    // Statistics
    Serial.print("    ");
    if (totalTriggers < 10) Serial.print(" ");
    Serial.print(totalTriggers);
    Serial.print("   | ");
    
    Serial.print("  ");
    if (totalArms < 10) Serial.print(" ");
    Serial.print(totalArms);
    Serial.print("  | ");
    
    // System status
    if (currentState == ALARM) {
      Serial.println("ALARM!");
    } else if (currentState == TRIGGERED) {
      Serial.println("ALERT");
    } else if (currentState == ARMED) {
      Serial.println("SECURE");
    } else {
      Serial.println("SAFE");
    }
    
    lastDisplay = millis();
  }
}