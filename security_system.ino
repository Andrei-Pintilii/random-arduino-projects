#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Pin Definitions
#define SDA_PIN 13
#define SCK_PIN 12
#define MOSI_PIN 11
#define MISO_PIN 10
#define RST_PIN 9

#define RED_LED_PIN 8
#define BUZZER_PIN 7
#define GREEN_LED_PIN 6
#define WHITE_BUTTON_PIN 5
#define BLUE_BUTTON_PIN 4
#define RED_BUTTON_PIN 3
#define SERVO_PIN 2

// Initialize the RFID and LCD objects
MFRC522 mfrc522(SDA_PIN, RST_PIN);  // Create MFRC522 instance.
LiquidCrystal_I2C lcd(0x27, 16, 2);  // Set LCD address and size (16x2)

Servo gateServo;  // Create Servo object to control the gate

// Correct button sequence (example)
int correctSequence[] = {WHITE_BUTTON_PIN, BLUE_BUTTON_PIN, RED_BUTTON_PIN};
int userSequence[3];  // Store user button inputs
int sequenceIndex = 0;

int triesLeft = 3;
bool accessGranted = false;

// RFID card UID to match (Example UID)
byte validUID[] = {0x04, 0x8F, 0x12, 0x3A};  // Replace with your card's UID

void setup() {
  // Start serial communication for debugging
  Serial.begin(9600);

  // Initialize the RFID module
  SPI.begin();  // Initiate SPI bus
  mfrc522.PCD_Init();  // Initialize the RFID reader

  // Initialize the LCD
  lcd.begin(16, 2);
  lcd.setBacklight(true);
  lcd.clear();

  // Initialize the Servo
  gateServo.attach(SERVO_PIN);

  // Set button pins as input with pull-up resistors
  pinMode(WHITE_BUTTON_PIN, INPUT_PULLUP);
  pinMode(BLUE_BUTTON_PIN, INPUT_PULLUP);
  pinMode(RED_BUTTON_PIN, INPUT_PULLUP);

  // Set LED and buzzer pins as outputs
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
}

void loop() {
  lcd.clear();
  lcd.print("test");
  // Check for new RFID card
  if (mfrc522.PICC_IsNewCardPresent()) {
    if (mfrc522.PICC_ReadCardSerial()) {
      // Print UID of the card to Serial Monitor
      Serial.print("UID Value: ");
      for (byte i = 0; i < mfrc522.uid.size; i++) {
        Serial.print(mfrc522.uid.uidByte[i], HEX);
        Serial.print(" ");
      }
      Serial.println();

      // Check if the card UID matches the valid one
      if (compareUID(mfrc522.uid.uidByte, validUID)) {
        lcd.clear();
        lcd.print("Valid Card!");
        accessGranted = true;
        triesLeft = 3;  // Reset the tries left
      } else {
        lcd.clear();
        lcd.print("Invalid Card!");
        accessGranted = false;
      }
      
      delay(1000);  // Wait for a second
      mfrc522.PICC_HaltA();  // Halt the card
    }
  }

  // If the card is valid, ask for the button sequence
  if (accessGranted) {
    lcd.clear();
    lcd.print("Enter Code");

    while (sequenceIndex < 3 && triesLeft > 0) {
      // Wait for a button press
      if (digitalRead(WHITE_BUTTON_PIN) == LOW) {
        userSequence[sequenceIndex] = WHITE_BUTTON_PIN;
        sequenceIndex++;
        delay(500);  // Debounce delay
      }
      if (digitalRead(BLUE_BUTTON_PIN) == LOW) {
        userSequence[sequenceIndex] = BLUE_BUTTON_PIN;
        sequenceIndex++;
        delay(500);  // Debounce delay
      }
      if (digitalRead(RED_BUTTON_PIN) == LOW) {
        userSequence[sequenceIndex] = RED_BUTTON_PIN;
        sequenceIndex++;
        delay(500);  // Debounce delay
      }

      // Check if the button sequence is complete
      if (sequenceIndex == 3) {
        if (checkSequence()) {
          lcd.clear();
          lcd.print("Correct Code!");
          digitalWrite(GREEN_LED_PIN, HIGH);
          gateServo.write(90);  // Open the gate
          tone(BUZZER_PIN, 1000, 500);  // Play "ding" sound
          delay(5000);  // Keep the gate open for 5 seconds
          gateServo.write(0);  // Close the gate
          digitalWrite(GREEN_LED_PIN, LOW);
          resetSystem();
        } else {
          lcd.clear();
          lcd.print("Incorrect Code!");
          tone(BUZZER_PIN, 500, 500);  // Buzzer sound
          delay(1000);
          triesLeft--;
          if (triesLeft == 0) {
            lcd.clear();
            lcd.print("Sorry, Wrong Code");
            digitalWrite(RED_LED_PIN, HIGH);  // Flash red LED
            delay(500);
            digitalWrite(RED_LED_PIN, LOW);
            delay(500);
            break;
          }
        }
        sequenceIndex = 0;  // Reset sequence index
      }
    }
  }
}

bool compareUID(byte *uid1, byte *uid2) {
  for (byte i = 0; i < 4; i++) {
    if (uid1[i] != uid2[i]) {
      return false;
    }
  }
  return true;
}

bool checkSequence() {
  for (int i = 0; i < 3; i++) {
    if (userSequence[i] != correctSequence[i]) {
      return false;
    }
  }
  return true;
}

void resetSystem() {
  triesLeft = 3;
  accessGranted = false;
  lcd.clear();
  lcd.print("System Reset");
  delay(2000);  // Wait for reset
}
