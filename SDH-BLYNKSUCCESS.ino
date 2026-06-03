/* Fill in information from Blynk Device Info here */
#define BLYNK_TEMPLATE_ID "TMPL6fxJmjqaJ"
#define BLYNK_TEMPLATE_NAME "SDH SMART PARKING"
#define BLYNK_AUTH_TOKEN "myPRse57xKVawNA_W3OdqLJgq_SzJiyK"

#include <ESP8266WiFi.h>
#define BLYNK_PRINT Serial
#include <BlynkSimpleEsp8266.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>

const char* ssid = "zahra_2.4GHz";
const char* pass = "DCS23070";

#define SS_PIN D4         // SPI Chip Select Pin (GPIO2)
#define RST_PIN D3        // RFID Reset Pin (GPIO0)
#define GREEN_LED D1      // Green LED Pin (GPIO5)
#define RED_LED D2        // Red LED Pin (GPIO4)
#define YELLOW_LED D0     // Yellow LED Pin (GPIO16)
#define IR_SENSOR_PIN A0  // IR Sensor Pin (Analog pin)

MFRC522 rfid(SS_PIN, RST_PIN);  // Create MFRC522 instance
Servo gateServo;                // Create servo instance

const unsigned long bookingDuration = 25 * 1000; // 15 seconds in milliseconds
const unsigned long gracePeriod = 5 * 1000;     // 5 seconds in milliseconds
bool irSensorActive = false;
bool spotBooked = false;
unsigned long bookingStartTime = 0;

void setup() {
  Serial.begin(115200);   // Start serial communication at 115200 baud rate
  SPI.begin();            // Init SPI bus
  rfid.PCD_Init();        // Init RFID module
  gateServo.attach(D8);   // Attach servo to pin D8 (GPIO15)
  gateServo.write(170);   // Close the gate initially

  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(IR_SENSOR_PIN, INPUT);

  digitalWrite(GREEN_LED, HIGH); // Initially green LED is on
  digitalWrite(RED_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);

  // Connect to WiFi
  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("Connected to WiFi");

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass); // Connect to Blynk
  Serial.println("Connected to Blynk");
  String connectionBlynk="Connected to Wifi and Blynk!";
  Blynk.virtualWrite(V0, connectionBlynk); 
  delay(2000);
  String messageAvail = "Parking Available.";
  Serial.println(messageAvail);
  Blynk.virtualWrite(V0, messageAvail); 
  Blynk.virtualWrite(V1, 1); // Initially green LED is on in Blynk app
  Blynk.virtualWrite(V2, 0);
  Blynk.virtualWrite(V3, 0);
}

void loop() {
  Blynk.run(); // Run Blynk

  if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
    // RFID tag detected
    String rfidMessage = "RFID tag detected: ";
    for (byte i = 0; i < rfid.uid.size; i++) {
      rfidMessage += (rfid.uid.uidByte[i] < 0x10 ? " 0" : " ");
      rfidMessage += String(rfid.uid.uidByte[i], HEX);
    }
    Serial.println(rfidMessage);
    Blynk.virtualWrite(V0, rfidMessage); // Send RFID tag detected message to Blynk app
    digitalWrite(GREEN_LED, LOW);   // Turn off green LED
    digitalWrite(YELLOW_LED, HIGH); // Turn on yellow LED
    Blynk.virtualWrite(V1, 0); // Initially green LED is on in Blynk app
    Blynk.virtualWrite(V2, 1);

    if (spotBooked && (millis() - bookingStartTime <= bookingDuration)) {
      // Within booking duration, user tapped card again
      openGate();             // Open the gate upon RFID scan
      delay(5000);            // Keep the gate open for 6 seconds
      closeGate(); 
      digitalWrite(GREEN_LED, HIGH); // Turn on green LED to indicate thank you message
      digitalWrite(YELLOW_LED, LOW);
      digitalWrite(RED_LED, LOW);    // Turn off red LED
      Blynk.virtualWrite(V1, 1); // Initially green LED is on in Blynk app
      Blynk.virtualWrite(V2, 0);
      Blynk.virtualWrite(V3, 0);
      String thankYouMessage = "Thank you for using SDH SMART PARKING";
      Serial.println(thankYouMessage);
      Blynk.virtualWrite(V0, thankYouMessage); // Send thank you message to Blynk app
      delay(3000);            // Display message for 3 seconds
      String messageAvail = "Parking Available.";
      Serial.println(messageAvail);
      Blynk.virtualWrite(V0, messageAvail);
      irSensorActive = true;  // Activate IR sensor after card tap
      delay(1000);            // Delay for 1 second to detect motorcycle motion
      irSensorActive = false; // Deactivate IR sensor after detection
      spotBooked = false;       
    } else {
      openGate();             // Open the gate upon RFID scan
      irSensorActive = true;  // Activate IR sensor after card tap
      spotBooked = true;      // Mark the spot as booked
      bookingStartTime = millis(); // Record the time of the booking
      Blynk.virtualWrite(V0, "Spot booked"); // Send spot booked message to Blynk app
      digitalWrite(YELLOW_LED, LOW);  // Turn off yellow LED
      digitalWrite(RED_LED, HIGH);    // Turn on red LED
      Blynk.virtualWrite(V2, 0);
      Blynk.virtualWrite(V3, 1);
      delay(1000);                    // Delay for 1 second to detect motorcycle motion
      irSensorActive = false;         // Deactivate IR sensor after detection
      String irSensorMessage = "IR sensor deactivated. Motorcycle detected.";
      Serial.println(irSensorMessage);
      Blynk.virtualWrite(V0, irSensorMessage); // Send motorcycle detected message to Blynk app
      delay(4000);
      closeGate();                    // Close gate after detecting motion
    }
  }


  // Check if booking duration has expired
  if (spotBooked) {
    unsigned long elapsedTime = millis() - bookingStartTime; // Calculate elapsed time since booking

    // Check if booking has expired
    if (elapsedTime > bookingDuration) {
      if (elapsedTime > bookingDuration + gracePeriod) {
        digitalWrite(GREEN_LED, HIGH); // Turn on green LED after grace period
        digitalWrite(RED_LED, LOW); // Turn on green LED after grace period
        Blynk.virtualWrite(V1, 1); 
        Blynk.virtualWrite(V3, 0); 
        spotBooked = false;            // Mark the spot as not booked
        String bookingExpiredMessage = "Booking expired. Spot available.";
        Serial.println(bookingExpiredMessage);
        Blynk.virtualWrite(V0, bookingExpiredMessage); // Send booking expired message to Blynk app
      } else {
        Blynk.logEvent("notification");
        digitalWrite(GREEN_LED, LOW); // Turn off green LED during grace period
        Blynk.virtualWrite(V1, 0); // Initially green LED is on in Blynk app
        String gracePeriodMessage = "Your booking has expired. 5 minutes left.";
        Serial.println(gracePeriodMessage);
        Blynk.virtualWrite(V0, gracePeriodMessage); // Send grace period message to Blynk app
        delay(2000);
        // Flash yellow LED for 5 seconds
        for (int i = 0; i < 5; i++) {
          digitalWrite(YELLOW_LED, HIGH);
          Blynk.virtualWrite(V2, 1);
          delay(500);
          digitalWrite(YELLOW_LED, LOW);
          Blynk.virtualWrite(V2, 0);
          delay(500);
        }
        String exceededBookingTimeMessage = "Exceed booking time!!";
        Serial.println(exceededBookingTimeMessage);
        Blynk.virtualWrite(V0, exceededBookingTimeMessage); // Send exceeded booking time message to Blynk app
        delay(2000);
      }
    }
  }

  delay(1000); // Delay 1 second between loops to manage serial output
}

void openGate() {
  gateServo.write(0); // Open the gate (0 degrees position)
  Blynk.virtualWrite(V0, "Gate opened"); // Send gate opened message to Blynk app
}

void closeGate() {
  gateServo.write(170); // Close the gate (170 degrees position)
  Blynk.virtualWrite(V0, "Gate closed"); // Send gate closed message to Blynk app
}

