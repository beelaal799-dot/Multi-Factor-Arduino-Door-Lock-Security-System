// Include Libraries
// Include a library for the encoder
#include <Keypad.h>
#include <Password.h>
#include <Encoder.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>
Servo servo;
LiquidCrystal_I2C lcd(0x27, 16, 1);

// State variables
byte a = 0; // A byte stores an unsigned number, from 0 to 255
byte maxPasswordLength = 4;            
byte currentPasswordLength = 0;
bool value = true; // a bool holds one of two values: true or false
bool puzzleActivated = false;
bool lightPassed = false;
bool rotaryPassed = false;
int counter = 0;
int currentStateCLK;
int previousStateCLK;
Password password = Password("0123");  // The password class is used to make it easier to handle passwords
unsigned long lastInteractionTime = 0;
const unsigned long timeoutDuration = 15000; // Unsigned long variables are extended size variables for number storage, and store 32 bits (4 bytes)


// LED pins
int ledGreen = 5;
int ledRed = 6;


// Sensor pins
int photoResPin = A1;
int motionSensor = A0;


// Rotary Encoder pins
int rotaryClk = 3; // Output A
int rotaryD = 2; // Output B
int rotaryS1 = A3; // Button Pin


// Keypad setup
const byte numRows = 4; // The const stands for 'constant,' this means that the variable can be used just as any other variables of its type, but its value cannot be changed
const byte numCols = 4; 


//keymap defines the key pressed according to the row and columns just as appears on the keypad
char keymap[numRows][numCols]= 
{
    {'1', '2', '3', 'A'}, 
    {'4', '5', '6', 'B'}, 
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};
//Code that shows the the keypad connections to the arduino terminals
byte rowPins[numRows] = {11, 4, 10, 8}; // This array is the pin connections for the four rows
byte colPins[numCols]= {7, 9, 13, 12}; // This array is the pin connections for the four columns


//initializes an instance of the Keypad class
Keypad myKeypad= Keypad(makeKeymap(keymap), rowPins, colPins, numRows, numCols);


// Define variables that will track states, initialize objects for hardware components
const int servoRestPosition = 90;  // Starting position for the servo


void setup() 
{
    // Output devices
    pinMode(ledGreen, OUTPUT);
    pinMode(ledRed, OUTPUT);


    // Input devices
    pinMode(photoResPin, INPUT);
    pinMode(motionSensor, INPUT);
    pinMode(rotaryClk, INPUT);
    pinMode(rotaryD, INPUT);
    pinMode(rotaryS1, INPUT);


    servo.attach(A2); // Initialize the servo to the pin that it is connected to 
    servo.write(servoRestPosition); // Rotate the servo to the starting position


    // Initialize the LCD display with the correct layout of rows and columns (16, 1)
    Serial.begin(9600);
    lcd.init();
    lcd.backlight();
    lcd.begin(16, 1);

    // Print out we welcome message to the LCD to let the user know that this is a puzzle box
    lcd.setCursor(0, 0);
    lcd.print("WELCOME TO DOOR");
    delay(1000);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("LOCK SYSTEM");
    delay(1000);
    lcd.clear();


    // Detect the output from the rotary encoder
    previousStateCLK = digitalRead(rotaryClk);
}

// After setup, it runs over and over again, in an eternal loop.
void loop() 
{

    unsigned long currentTime = millis(); // Unsigned long variables are extended size variables for number storage, and store 32 bits (4 bytes)


    int lightValue = analogRead(photoResPin); // Detecting the rays of light from the photoresistor and assigning it to a variable that will make decisions later


    lcd.setCursor(0, 0);
    lcd.print("ENTER PASSWORD ");


    // Step 1: Motion detection
    if (!puzzleActivated && digitalRead(motionSensor) == HIGH) {
        lcd.setCursor(0, 0);
        lcd.print("Motion Detected");
        digitalWrite(ledGreen, HIGH);
        puzzleActivated = true;
        lastInteractionTime = currentTime;
        delay(5000);
        lcd.clear();
        digitalWrite(ledGreen, LOW);
    }


    // Step 2: Light sensor check (only if motion was detected) 
    if (puzzleActivated && !lightPassed) {
        int lightValue = analogRead(photoResPin);
        lcd.setCursor(0, 0);
        lcd.clear();
        lcd.print("Shine light...");

        if (lightValue > 800) {
            lcd.clear();
            lcd.print("Light Detected!");
            lightPassed = true;
            digitalWrite(ledGreen, HIGH);
            lastInteractionTime = currentTime;
            delay(5000);
            lcd.clear();
            digitalWrite(ledGreen, LOW);
        }
    }

      

    // Step 3: Rotary encoder check (only if motion and light detected)
    if (puzzleActivated && !rotaryPassed) {
        //  Determining whether the second step of the sequence has been done by reading the output from the rotary and renew the state of the aState variable
        currentStateCLK = digitalRead(rotaryClk); 
        if (currentStateCLK != previousStateCLK) {
            if (digitalRead(rotaryD) != currentStateCLK) {
                counter--;
            } else {
                counter++;
            }
            Serial.print("Position: ");
            Serial.println(counter);
        }
        previousStateCLK = currentStateCLK;


        if (counter > 5) {
            lcd.clear();
            lcd.print("Correct Spin!");
            rotaryPassed = true;
            digitalWrite(ledGreen, HIGH);
            lastInteractionTime = currentTime;
            delay(5000);
            lcd.clear();
            digitalWrite(ledGreen, LOW);
        }
    }


    // Step 4: Password entry (if light, motion, and rotary passed)
    if (puzzleActivated && lightPassed && rotaryPassed) {
        
    char keypressed = myKeypad.getKey();
    if (keypressed != NO_KEY) {
        lastInteractionTime = currentTime;

        if (keypressed == 'C') {
                resetPuzzle();
            } else if (keypressed == 'D') {
                lcd.clear();
                lcd.print("Admin Access");
                digitalWrite(ledGreen, HIGH);
                servo.write(0);
                delay(5000);
                lcd.clear();
                resetPuzzle();
            }    
            else {
                lcd.setCursor(a, 1);
                lcd.print("*");
                a++;
                currentPasswordLength++;
                password.append(keypressed);
            }

            if (currentPasswordLength == 4) {
                if (password.evaluate()) {
                    lcd.clear();
                    lcd.print("Access Granted");
                    digitalWrite(ledGreen, HIGH);
                    servo.write(0);
                    delay(5000);
                    lcd.clear();
                } else {
                    lcd.clear();
                    lcd.print("WRONG PASSWORD");
                    digitalWrite(ledRed, HIGH);
                    delay(5000);
                    resetPuzzle();
                }
            }
        
            Serial.println(keypressed);
            lcd.print(keypressed);
        }
    }


    

    // Auto reset if no interaction for too long
    if (puzzleActivated && (currentTime - lastInteractionTime > timeoutDuration)) {
        lcd.clear();
        lcd.print("Timeout - Reset");
        delay(2500);
        resetPuzzle();
        }
}

// This is a method, the reason this is used is because it reduces the amount of code needed to be entered, with a method you can enter one line of code to use the entire method
void resetPuzzle() {
    lcd.clear();
    servo.write(90); // Lock
    password.reset();
    currentPasswordLength = 0;
    a = 0;
    puzzleActivated = false;
    lightPassed = false;
    digitalWrite(ledGreen, LOW);
    digitalWrite(ledRed, LOW);
    lcd.print("Reset Complete");
    digitalWrite(ledRed, HIGH);
    delay(5000);
    lcd.clear();
    digitalWrite(ledRed, LOW);
}