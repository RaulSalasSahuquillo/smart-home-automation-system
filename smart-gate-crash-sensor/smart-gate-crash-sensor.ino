#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Servo.h>

// Screen dimensions for the OLED display
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1 
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Hardware pins layout
const int trigPin = 9;         // Ultrasonic sensor trigger pin
const int echoPin = 10;        // Ultrasonic sensor echo pin
const int servoPin = 3;        // Servo motor signal pin
const int pirPin = 4;          // PIR motion sensor pin
const int ledPin = 5;          // Security light pin
const int buzzerPin = 6;       // Alarm buzzer pin
const int crashPin = 13;       // Crash sensor / button input pin

Servo gateServo;               // Create a servo object to control the gate

// Distance and gate status variables
int distance = 0;              // Stores the current distance reading in cm
bool isGateOpen = false;       // Keeps track of whether the gate is open or closed
const int thresholdDist = 15;  // Distance in cm to automatically open the gate

// Nighttime alarm tracking variables
bool isAlarmActive = false;    // Flags if the intruder alarm is currently firing
int totalFlashes = 0;          // Counts how many times the alarm has blinked
bool ledBuzzerState = false;   // Toggles high/low to handle the flashing effect

// Manual override settings for nighttime via crash sensor
bool isManualOpenActive = false;            // Flags if the 10-second manual open is active
unsigned long manualOpenStartTime = 0;      // Stores the exact millisecond the sensor was triggered
const unsigned long manualOpenDuration = 10000; // How long to stay open (10 seconds)

// Non-blocking timer markers (using millis instead of delay)
unsigned long prevMinuteTime = 0;   // Tracks the 1-minute day/night cycle
unsigned long prevAlarmTime = 0;    // Tracks the quick alarm flash interval
unsigned long prevSonarTime = 0;    // Tracks how often we ping the ultrasonic sensor
unsigned long prevOledTime = 0;     // Tracks the screen refresh rate

// System configuration intervals
const unsigned long minuteInterval = 60000; // 60 seconds for day mode, 60 for night mode
const int flashInterval = 200;              // Flashing speed of the alarm (200ms)
bool isDaytime = true;                      // Start the system in daytime mode

void setup() {
  Serial.begin(9600);          // Open the serial monitor for debugging

  // Define input and output behaviors for our pins
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(pirPin, INPUT);    
  pinMode(ledPin, OUTPUT);   
  pinMode(buzzerPin, OUTPUT); 
  pinMode(crashPin, INPUT);    // Set up the crash sensor pin as a digital input

  gateServo.attach(servoPin);  // Wake up the servo on pin 3
  gateServo.write(0);          // Explicitly set the gate to 0 degrees (closed) at startup

  // Initialize the OLED display screen
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("OLED Error")); // Print to console if the screen wire is loose
    for(;;);                         // Lock the code here if the screen isn't working
  }
  display.clearDisplay();            // Wipe any random static off the screen
  display.setTextColor(SSD1306_WHITE); // Set the default text color to white
  Serial.println("System started..."); // Let the console know setup is done
}

// Quick helper function to get a clean distance reading from the ultrasonic sensor
int readFastDistance() {
  digitalWrite(trigPin, LOW);        // Clear the trigger pin line
  delayMicroseconds(2);              // Wait a tiny bit
  digitalWrite(trigPin, HIGH);       // Fire a 10-microsecond sound pulse
  delayMicroseconds(10);             // Keep it high for the required duration
  digitalWrite(trigPin, LOW);        // Shut the pulse down
  
  // Measure how long the echo takes to return (with a 20ms maximum timeout)
  long duration = pulseIn(echoPin, HIGH, 20000); 
  if (duration == 0) return distance;            // If it timed out, just return the last known distance
  return duration * 0.034 / 2;                   // Convert time of flight into actual centimeters
}

void loop() {
  unsigned long currentMillis = millis();        // Grab the absolute elapsed time since startup

  // Read current sensor readings
  int motionDetected = digitalRead(pirPin);      // Check if the PIR sensor sees any movement
  int crashState = digitalRead(crashPin);        // Read the current state of the crash sensor

  // Handle the automatic day and night cycle switch every 60 seconds
  if (currentMillis - prevMinuteTime >= minuteInterval) {
    prevMinuteTime = currentMillis;              // Save this timestamp for the next cycle calculation
    isDaytime = !isDaytime;                      // Flip the daytime flag to its opposite state
  }

  // Monitor crash sensor trigger (only active at night and when pressed it reads LOW)
  if (!isDaytime && crashState == LOW && !isManualOpenActive) {
    isManualOpenActive = true;                   // Turn on the 10-second manual open mode
    manualOpenStartTime = currentMillis;         // Tag the exact millisecond it started
    isAlarmActive = false;                       // Instantly cancel the alarm if it was currently blasting
  }

  // Manage the 10-second countdown for the manual override
  if (isManualOpenActive) {
    if (currentMillis - manualOpenStartTime >= manualOpenDuration) {
      isManualOpenActive = false;                // 10 seconds are up, hand control back to normal night mode
    }
  }

  // Central logic module for security, lighting, and alarms
  if (!isDaytime) { 
    // NIGHTTIME LOGIC
    
    if (isManualOpenActive) {
      // Safe override mode: keep light steady on and ensure the alarm stays quiet
      digitalWrite(ledPin, HIGH);                
      noTone(buzzerPin);                         
      isAlarmActive = false;                     
    } 
    else {
      // Normal night behavior: trigger alarm if an intruder passes the PIR sensor
      if (motionDetected == HIGH && !isAlarmActive) {
        isAlarmActive = true;                    // Turn the alarm flag on
        totalFlashes = 0;                        // Reset the blink counter to zero
        ledBuzzerState = true;                   // Start the cycle with the light and sound on
        prevAlarmTime = currentMillis;           // Reset the blinking clock marker
        
        digitalWrite(ledPin, HIGH);              // Turn light on
        tone(buzzerPin, 1000);                   // Fire a 1kHz audio tone
      }

      // Handle the physical flashing and beeping of the active alarm
      if (isAlarmActive) {
        if (currentMillis - prevAlarmTime >= flashInterval) {
          prevAlarmTime = currentMillis;         // Reset the flash interval timer
          ledBuzzerState = !ledBuzzerState;      // Flip the high/low state
          
          if (ledBuzzerState) {
            digitalWrite(ledPin, HIGH);          // Light on
            tone(buzzerPin, 1000);               // Sound on
          } else {
            digitalWrite(ledPin, LOW);           // Light off
            noTone(buzzerPin);                   // Sound off
            totalFlashes++;                      // We finished a full on/off cycle, count it
          }

          if (totalFlashes >= 10) {
            isAlarmActive = false;               // Automatically shut down the alarm after 10 blinks
          }
        }
      } else {
        // Night status when safe: leave light on as a courtesy path light
        digitalWrite(ledPin, HIGH); 
        noTone(buzzerPin);                       
      }
    }
    
  } else {
    // DAYTIME LOGIC
    isManualOpenActive = false;                  // Clear the manual flag just in case
    isAlarmActive = false;                       // Turn off any remaining active alarms
    digitalWrite(ledPin, LOW);                   // Kill the lights
    noTone(buzzerPin);                           // Kill the buzzer sound
  }

  // Update the distance measurement from the sonar sensor every 100ms
  if (currentMillis - prevSonarTime >= 100) {
    prevSonarTime = currentMillis;               // Save the sonar timestamp
    distance = readFastDistance();               // Pull a fresh measurement
  }

  // Manage the physical positioning of the garage gate servo
  if (isDaytime) {
    // Daytime rule: open up automatically if an object gets within 15 cm
    if ((distance > 0) && (distance <= thresholdDist)) {
      isGateOpen = true;                         // Set state tracking variable to open
      gateServo.write(90);                       // Rotate physical servo arm to 90 degrees (Open)
      delay(2000);                               // Brief pause for stability
    } else {
      isGateOpen = false;                        // Set state tracking variable to closed
      gateServo.write(0);                        // Rotate physical servo arm back to 0 degrees (Closed)
      delay(2000);                               // Brief pause for stability
    }
  } else {
    // Nighttime rule: stay closed unless the 10-second manual override countdown is running
    if (isManualOpenActive) {
      isGateOpen = true;                         // Set state tracking variable to open
      gateServo.write(90);                       // Lift the gate for the guest
    } else {
      isGateOpen = false;                        // Set state tracking variable to closed
      gateServo.write(0);                        // Lock it down at 0 degrees
    }
  }

  // Refresh the OLED UI screen layout every 200ms
  if (currentMillis - prevOledTime >= 200) {
    prevOledTime = currentMillis;                // Update the OLED interval clock
    
    display.clearDisplay();                      // Flush old pixels before drawing new layout
    
    // Header section: small text for basic sensor readings
    display.setTextSize(1);                      // Set a clean, small standard font size
    display.setCursor(0, 0);                     // Jump to top left corner
    display.print("Dist: ");                     // Display label
    display.print(distance);                     // Draw current distance value
    display.print("cm");                         // Unit label

    display.setCursor(75, 0);                    // Shift cursor to the right side of header
    display.print("PIR: ");                      // Motion label
    // If override is running, hide raw motion readings to prevent screen flickering
    display.print((motionDetected == HIGH && !isManualOpenActive) ? "YES" : "NO");

    // Middle section: Large text displaying current operational mode
    display.setTextSize(2);                      // Scale up to double size text
    display.setCursor(0, 15);                    // Place cursor just below header line
    if (isAlarmActive) {
      display.print("ALARM!");                   // Critical alert message
    } else if (isManualOpenActive) {
      display.print("MANUAL 10s");               // Notification for override countdown
    } else if (isDaytime) {
      display.print("DAY MODE");                 // Daytime status tag
    } else {
      display.print("NIGHT MODE");               // Normal nighttime status tag
    }

    display.drawLine(0, 35, 128, 35, SSD1306_WHITE); // Draw a crisp horizontal divider rule

    // Bottom section: Gate state tracker layout
    display.setTextSize(1);                      // Drop text size down for labeling
    display.setCursor(0, 40);                    // Align right under the divider line
    display.print("Gate Status:");

    display.setTextSize(2);                      // Pop text size up to make state readable
    display.setCursor(0, 50);                    // Position text at the very bottom edge
    display.print(isGateOpen ? "OPEN" : "CLOSED"); // Print the dynamic gate string

    display.display();                           // Push everything we just drew onto the physical glass
  }
}