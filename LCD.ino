#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>

// LCD setup
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Keypad layout
char keys[4][4] = {
  {'M', 'C', ' ', ' '},
  {'8', '9', 'D', 'I'},
  {'4', '5', '6', '7'},
  {'0', '1', '2', '3'}
};

// Keypad pin mapping
byte rowPins[4] = {2, 3, 4, 5};
byte colPins[4] = {9, 8, 7, 6};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, 4, 4);

// Globals
String phoneNumber = "";
bool incomingCall = false;
bool callActive = false;
bool dialing = false;

// Wait for SIM800L response
bool waitForResponse(String expected, unsigned long timeout) {
  unsigned long startTime = millis();
  String response = "";
  while (millis() - startTime < timeout) {
    while (Serial.available()) {
      char c = Serial.read();
      response += c;
      if (response.indexOf(expected) != -1) {
        return true;
      }
    }
  }
  return false;
}

void setup() {
  Wire.begin();
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Checking SIM800L");

  Serial.begin(9600);
  delay(2000);
  while (Serial.available()) Serial.read();

  Serial.println("AT");
  if (!waitForResponse("OK", 3000)) {
    lcd.clear();
    lcd.print("No AT Response!");
    while (true);
  }

  Serial.println("AT+CPIN?");
  if (!waitForResponse("READY", 3000)) {
    lcd.clear();
    lcd.print("SIM Missing/LOCK");
    while (true);
  }

  Serial.println("AT+CMGF=1"); // Text mode
  delay(1000);

  Serial.println("AT+CNMI=2,2,0,0,0"); // Immediate display of SMS
  delay(1000);

  lcd.clear();
  lcd.print("SIM Ready");
  delay(2000);
  lcd.clear();
  lcd.print("Enter Number:");
}

void loop() {
  if (Serial.available()) {
    String serialData = Serial.readStringUntil('\n');
    serialData.trim();

    // Handle Incoming Call
    if (serialData == "RING") {
      lcd.clear();
      lcd.print("Incoming Call");
      incomingCall = true;
      callActive = false;
    }

    // Handle SMS Received
    else if (serialData.startsWith("+CMT:")) {
      String header = serialData;
      String message = Serial.readStringUntil('\n');
      message.trim();

      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("SMS Received:");
      lcd.setCursor(0, 1);
      lcd.print(message.substring(0, 16));
      delay(5000);
      lcd.clear();
      lcd.print("Enter Number:");
    }

    // Call Connected
    else if (serialData.indexOf("CONNECT") != -1 || serialData.indexOf("VOICE") != -1) {
      lcd.clear();
      lcd.print("Call Connected");
      incomingCall = false;
      callActive = true;
      dialing = false;
      delay(2000);
    }

    // Call Ended
    else if (serialData.indexOf("NO CARRIER") != -1 || serialData.indexOf("BUSY") != -1 || serialData.indexOf("NO ANSWER") != -1) {
      lcd.clear();
      lcd.print("Call Disconnect");
      delay(2000);
      lcd.clear();
      lcd.print("Enter Number:");
      phoneNumber = "";
      incomingCall = false;
      callActive = false;
      dialing = false;
    }
  }

  char key = keypad.getKey();
  if (key) {
    if (key >= '0' && key <= '9') {
      if (phoneNumber.length() < 15) {
        phoneNumber += key;
        lcd.setCursor(0, 1);
        lcd.print(phoneNumber);
      }
    }

    else if (key == 'C') {
      Serial.println("ATH");  // End call
      phoneNumber = "";
      lcd.clear();
//      lcd.print("Ended");
      delay(2000);
      lcd.clear();
      lcd.print("Enter Number:");
      incomingCall = false;
      callActive = false;
      dialing = false;
    }

    else if (key == 'D') {
      if (phoneNumber.length() >= 10) {
        lcd.clear();
        lcd.print("Dialing...");
        Serial.print("ATD");
        Serial.print(phoneNumber);
        Serial.println(";");
        dialing = true;
        callActive = false;
      } else {
        lcd.setCursor(0, 1);
        lcd.print("Min 10 digits!");
        delay(1500);
        lcd.setCursor(0, 1);
        lcd.print("                ");
        lcd.setCursor(0, 1);
        lcd.print(phoneNumber);
      }
    }

    else if (key == 'I') {
      if (incomingCall) {
        lcd.clear();
        lcd.print("Answering...");
        Serial.println("ATA");
        delay(3000);
        lcd.clear();
        lcd.print("Call Connected");
        incomingCall = false;
        callActive = true;
      }
    }

    else if (key == 'M') {
      if (phoneNumber.length() >= 10) {
        lcd.clear();
        lcd.print("Sending Msg...");
        Serial.println("AT+CMGF=1");
        delay(1000);
        Serial.print("AT+CMGS=\"");
        Serial.print(phoneNumber);
        Serial.println("\"");
        delay(1000);
        Serial.print("Hello from Arduino!");
        Serial.write(26);  // CTRL+Z
        delay(2000);
        lcd.setCursor(0, 1);
        lcd.print("Msg Sent!");
        delay(2000);
        lcd.clear();
        lcd.print("Enter Number:");
        phoneNumber = "";
      } else {
        lcd.setCursor(0, 1);
        lcd.print("Min 10 digits!");
        delay(1500);
        lcd.setCursor(0, 1);
        lcd.print("                ");
        lcd.setCursor(0, 1);
        lcd.print(phoneNumber);
      }
    }
  }
}
