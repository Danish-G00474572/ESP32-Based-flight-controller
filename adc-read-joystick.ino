
int sensorPin = 2;
int sensorPin2 = 3; 
int sensorPin3 = 0; 
int sensorPin4 = 1;   


void setup() {
  // declare the ledPin as an OUTPUT:
  Serial.begin(9600);
}

void loop() {

delay(500);
  Serial.println(analogRead(sensorPin));
  Serial.println(analogRead(sensorPin2));
  Serial.println(analogRead(sensorPin3));
  Serial.println(analogRead(sensorPin4));
  Serial.println();
  Serial.println();
  Serial.println();
}
