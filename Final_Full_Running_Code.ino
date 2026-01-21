#define BLYNK_TEMPLATE_ID "TMPL32KAfJ1dv"
#define BLYNK_TEMPLATE_NAME "Smart Swimming Pool"
// #define BLYNK_AUTH_TOKEN "Hh-NFFaCdx6Y5VdFJr0ijDzhOc2CMoqe"
#define BLYNK_PRINT Serial
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>

#include <Adafruit_Sensor.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include "MPU6050.h"


char auth[] = "Hh-NFFaCdx6Y5VdFJr0ijDzhOc2CMoqe";

char ssid[] = "realme 6";  // type your wifi name
char pass[] = "sumit123";  // type your wifi password

BlynkTimer timer;
float calibration_value = 21.34 - 0.7; //21.34 - 0.7
int phval = 0; 
unsigned long int avgval; 
int buffer_arr[10], tempValue; // Changed 'temp' to 'tempValue'
sensors_event_t tempEvent;

float ph_act;

MPU6050 mpu;
int16_t ax, ay, az;
int16_t gx, gy, gz;
int valax, valay, valaz;

#define DHT_PIN 4     // DHT22 sensor connected to GPIO 4
#define DHT_TYPE DHT22
// #define sensorPower 18
// #define sensorPin 14
#define ONE_WIRE_BUS 5 // Data wire for Dallas Temperature sensor plugged into port 2
#define ONE_WIRE_BUS 2
#define BUZZER_PIN 12 
#define YELLOW_LED_PIN 13
#define GREEN_LED_PIN 23
#define POWER_PIN  17 // ESP32 pin GPIO17 connected to water level sensor's VCC pin
#define SIGNAL_PIN 36 // ESP32 pin GPIO36 (ADC0) connected to water level sensor's signal pin

DHT dht(DHT_PIN, DHT_TYPE);
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

int value = 0; // variable to store the water level sensor value

void setup() {
  Wire.begin();
  pinMode(POWER_PIN, OUTPUT);   // configure pin as an OUTPUT water level sensor
  digitalWrite(POWER_PIN, LOW); // turn the sensor OFF water level sensor
  Blynk.begin(auth, ssid, pass);
  timer.setInterval(500L, display_pHValue);
  Serial.begin(115200);
    Serial.println("MPU6050 Data Monitoring");
  mpu.initialize();
  delay(1000);
  while (!Serial)
    delay(10); // will pause Zero, Leonardo, etc until serial console opens



  Serial.println("");
  delay(100);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(YELLOW_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  sensors.begin();
  dht.begin();
  sensors.begin();
}


void loop() {
   Blynk.run();
  timer.run();
  delay(2000);  // Adjust the delay based on your needs


   // Read Dallas Temperature sensor value
  Serial.print("Requesting temperatures...");
  sensors.requestTemperatures(); // Send the command to get temperatures
  Serial.println("DONE");
  float tempC = sensors.getTempCByIndex(0);
  // Print Dallas Temperature sensor value
  if (tempC != DEVICE_DISCONNECTED_C) {
    Serial.print("Dallas Temperature Sensor - Temperature: ");
    Serial.println(tempC);
  } else {
    Serial.println("Error: Could not read temperature data");
  }

  // Read DHT sensor values
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();


  // Read water level sensor value
  digitalWrite(POWER_PIN, HIGH);  // turn the sensor ON
  delay(10);                      // wait 10 milliseconds
  value = analogRead(SIGNAL_PIN); // read the analog value from sensor
  digitalWrite(POWER_PIN, LOW);   // turn the sensor OFF

  // Print DHT sensor values
  if (!isnan(temperature) && !isnan(humidity)) {
    Serial.print("DHT Sensor - Temperature: ");
    Serial.print(temperature);
    Serial.print(" °C\t");

    Serial.print("Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");
  } else {
    Serial.println("Failed to read from DHT sensor!");
  }

  for(int i = 0; i < 10; i++) { 
    buffer_arr[i] = analogRead(35);
    delay(30);
  }

mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);
  valax = map(ax, -17000, 17000, 0, 255);
  valay = map(ay, -17000, 17000, 0, 255);
  valaz = map(az, -17000, 17000, 0, 255);

    // Output the acceleration values
  Serial.print("Acceleration X: ");
  Serial.println(valax);
  Serial.print("Acceleration Y: ");
  Serial.println(valay);
  Serial.print("Acceleration Z: ");
  Serial.println(valaz);

// tempEvent = temp;

  for(int i = 0; i < 9; i++) {
    for(int j = i + 1; j < 10; j++) {
      if(buffer_arr[i] > buffer_arr[j]) {
        tempValue = buffer_arr[i]; // Changed 'temp' to 'tempValue'
        buffer_arr[i] = buffer_arr[j];
        buffer_arr[j] = tempValue; // Changed 'temp' to 'tempValue'
      }
    }
  }

  avgval = 0;
  for(int i = 2; i < 8; i++)
    avgval += buffer_arr[i];
  
  float volt = (float)avgval * 3.3 / 4096.0 / 6;  
  ph_act = -5.70 * volt + calibration_value;

  Serial.print("pH Val: ");
  Serial.println(ph_act);
  Blynk.virtualWrite(V4, ph_act);

  // Print analog sensor value
  Serial.print("The water sensor value: ");
  Serial.println(value);
     Blynk.virtualWrite(V0, temperature);
    Blynk.virtualWrite(V1, humidity);
     Blynk.virtualWrite(V2, value);
      Blynk.virtualWrite(V3, tempC);
   

   // Check if temperature is more than 40
  if (temperature > 40 || tempC > 40 || humidity > 60) {
    // If yes, ring the buzzer and blink the LED
    ringBuzzer();
    blinkYellowLED();
 
  }

if (value > 1600) {
  digitalWrite(GREEN_LED_PIN, HIGH);
  ringBuzzer();
  // Add delay to keep the LED on for a certain period
  delay(1000); // Adjust the delay time as needed
  digitalWrite(GREEN_LED_PIN, LOW); // Turn off the LED
}
if ( (valax < 122) || (valax > 127) || (valay < 126) || (valay > 135) )
  {
  digitalWrite(GREEN_LED_PIN, HIGH);
  ringBuzzer();
  // Add delay to keep the LED on for a certain period
  delay(1000); // Adjust the delay time as needed
  digitalWrite(GREEN_LED_PIN, LOW); // Turn off the LED
  }
} 
void ringBuzzer() {
  // You can customize the buzzer sound as per your requirement
  tone(BUZZER_PIN, 1000, 1000);  // Buzzer frequency: 1000 Hz, duration: 1 second
  delay(1000);  // Pause for a moment before allowing the buzzer to ring again
}

void display_pHValue() {
  // Code for displaying pH value, if needed
}
void blinkYellowLED() {
  // Blink the yellow LED
  digitalWrite(YELLOW_LED_PIN, HIGH);
  delay(1000);  // On time
  digitalWrite(YELLOW_LED_PIN, LOW);
  // delay(1000);  // Off time
}