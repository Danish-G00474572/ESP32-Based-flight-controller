#include "Communication.h" // All ESP-NOW setup, sending and receiving live here.
#include <Servo.h>
using namespace Communication; // Lets us use the communication function names directly.
#include <Wire.h>
#include <BMX055.h>
#include <Adafruit_BMP3XX.h>

DataPacket outgoing; // Your sensor code will fill these values before sending.
DataPacket incoming; // Joystick and switch values from the transmitter are stored here.
uint32_t lastSend = 0; // Used to send every 100 ms without blocking loop().

BMX055 imu;
Adafruit_BMP3XX bmp;


Servo LeftAileron;   //creating a servo object for the servos -
Servo RightAileron;
Servo Elevator;
Servo ESC;

float accelerationX = 0, accelerationY = 0, accelerationZ = 0; // g
float gyroX = 0, gyroY = 0, gyroZ = 0; // Degrees/second
float magneticX = 0, magneticY = 0, magneticZ = 0; // Microtesla
float temperatureC = 0;
float pressurePa = 0;

int joysticKLeftXLow = 4000;
int joysticKLeftYLow = 4000;
int joysticRightXLow = 4000;
int joysticRightYLow = 4000;

int joysticKLeftXHigh = 0;
int joysticKLeftYHigh = 0;
int joysticRightXHigh = 0;
int joysticRightYHigh = 0;

bool imuReady = false, bmpReady = false;
bool imuUpdated = false, bmpUpdated = false;

float rollDegrees = 0;
float pitchDegrees = 0;

float rollCorrection = 0;  // -100 to +100
float pitchCorrection = 0; // -100 to +100


void setup() {
  Serial.begin(115200); // Open Serial Monitor at 115200 baud.
  CommunicationInat();//initiates the communication vis ESP-NOW(reffer comunication.h line ~146)
  Wire.begin(3, 5); // C3 Super Mini: SDA = 3, SCL = 5.
  imuReady = imu.beginI2C(Wire, 0x18, 0x68, 0x10);
  bmpReady = bmp.begin_I2C(0x76, &Wire) || bmp.begin_I2C(0x77, &Wire);
}

void loop() {
  int RemapLeftX = map(incoming.leftX, )
  // Read the latest control packet. False means no NEW packet, not necessarily a lost link.
  if (receiveData(incoming)) {
    Serial.printf("LX:%u LY:%u RX:%u RY:%u | B:%u %u %u %u\n",
                  incoming.leftX, incoming.leftY, incoming.rightX, incoming.rightY,
                  incoming.switch1, incoming.switch2, incoming.switch3, incoming.switch4);
    // Your own modules can use incoming.rightX, incoming.switch3, and the other fields.
  }
  imuUpdated = imuReady && imu.update();

  // Use communicationFresh() to distinguish a short gap from a stale link.
  bool controlsAvailable = communicationFresh(500); // False after 500 ms without controls.
  // Your future servo/ESC logic can check controlsAvailable before using incoming.
  // Stored incoming values remain unchanged when the link becomes stale.

  if (millis() - lastSend >= 100) { // Send a sensor reply every 100 ms.
    lastSend = millis();
    // FIXED TEST VALUES ONLY. Replace with real sensor readings from your own headers.
    outgoing.temperatureC = 22.5f;
    outgoing.pressureHpa = 1013.25f;
    outgoing.accelerationZ = 1.0f;
    outgoing.gyroX = 0.0f;
    outgoing.magneticX = 25.0f;
    if (!sendData(outgoing)) Serial.println("Could not queue sensor packet.");
    if (!controlsAvailable) Serial.println("No recent transmitter controls.");
  }
  // Add your own servo, ESC, stabilisation and sensor functions here.
  delay(1); // Yield briefly to the system tasks.

  
if (incoming.switch2 == HIGH) {
  if (imuUpdated) {
    // Calculate tilt using your stored acceleration readings.
    // These calculations assume accelerationZ is approximately +1 g when level.
    rollDegrees = atan2f(accelerationY,accelerationZ) * RAD_TO_DEG;

    pitchDegrees = atan2f(-accelerationX,sqrtf(accelerationY * accelerationY +accelerationZ * accelerationZ)) * RAD_TO_DEG;

    // Convert -30 to +30 degrees into an opposite -100 to +100 correction.
    rollCorrection = constrain(-rollDegrees * 100.0f / maximumTilt,-100.0f,100.0f);

    pitchCorrection = constrain(-pitchDegrees * 100.0f / maximumTilt,-100.0f,100.0f);
  }
} else {
  rollCorrection = 0;
  pitchCorrection = 0;
}
  while (incoming.switch1 == high){   //remember to add a eeprom data storage in the future 
    if(incoming.leftX < joysticKLeftXLow)//left stick
    {
      joysticKLeftXLow = incoming.leftX;
    }
    else if(incoming.leftX>joysticKLeftXHigh){
      joysticKLeftXHigh = incoming.leftX;
    }
    if(incoming.leftY < joysticKLeftYLow)
    {
      joysticKLeftYLow = incoming.leftY;
    }
    else if(incoming.leftY>joysticKLeftYHigh){
      joysticKLeftYHigh = incoming.leftY;
    }

    if(incoming.rightX < joysticRightXLow) //right stick
    {
      joysticRightXLow = incoming.rightX;
    }
    else if(incoming.leftX>joysticRightXHigh){
      joysticRightXHigh = incoming.rightX;
    }
    if(incoming.rightY < joysticRightXLow)
    {
      joysticRightXLow = incoming.rightY;
    }
    else if(incoming.rightY>joysticKLeftYHigh){
      joysticRightYHigh = incoming.rightY;
    }
  }
  bmpUpdated = bmpReady && bmp.performReading();

  if (bmpUpdated) {
    temperatureC = bmp.temperature;
    pressurePa = bmp.pressure;
    Serial.Printfln("Pressure = @d ", pressurePa);
  }
















}
