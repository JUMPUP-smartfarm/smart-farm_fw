#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

/* =========================
   ESP32-S3-WROOM
   ========================= */
#define DHTPIN        4
#define DHTTYPE       DHT11

#define PUMP_IN1      10
#define PUMP_IN2      11

#define FAN_IN1       12
#define FAN_IN2       13

#define SOIL_ADC_PIN  1
#define LDR_ADC_PIN   2

#define LIGHT_LED_PIN 14

#define I2C_SDA_PIN   8
#define I2C_SCL_PIN   9
#define LCD_ADDR      0x27

/* =========================
   PWM 설정
   ========================= */
static const int PWM_FREQ = 5000;
static const int PWM_RES  = 8;

LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);
DHT dht(DHTPIN, DHTTYPE);

int soil_raw, ldr_raw;
int psoil;
int ledval;
int pledval;

// PWM 채널 핸들
int pump_pwm_channel;
int fan_pwm_channel;
int led_pwm_channel;

void setupPwmPin(int pin, int &channel) {
  channel = ledcAttach(pin, PWM_FREQ, PWM_RES);
  ledcWrite(channel, 0);
}

void pumpOff() {
  ledcWrite(pump_pwm_channel, 0);
  digitalWrite(PUMP_IN2, LOW);
}

void pumpOn(int pwm255) {
  ledcWrite(pump_pwm_channel, pwm255);
  digitalWrite(PUMP_IN2, LOW);
}

void fanOff() {
  ledcWrite(fan_pwm_channel, 0);
  digitalWrite(FAN_IN2, LOW);
}

void fanOn(int pwm255) {
  ledcWrite(fan_pwm_channel, pwm255);
  digitalWrite(FAN_IN2, LOW);
}

void lightOff() {
  ledcWrite(led_pwm_channel, 0);
}

void lightOn(int pwm255) {
  ledcWrite(led_pwm_channel, pwm255);
}

void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(14, OUTPUT);
  pinMode(7, INPUT_PULLUP);

  int read = digitalRead(7);
  Serial.println(read);
  if (read == HIGH){
    digitalWrite(14, HIGH);
  }else{
    digitalWrite(14, LOW);
  }

  // I2C + LCD
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0,0);
  lcd.print("SmartFarm Start!");
  lcd.setCursor(0,1);
  lcd.print("   - 2026.01.12 -");

  Serial.println("스마트팜 START!");
  delay(4000);

  dht.begin();

  // PWM 초기화 (신버전 API)
  setupPwmPin(PUMP_IN1, pump_pwm_channel);
  setupPwmPin(FAN_IN1,  fan_pwm_channel);
  setupPwmPin(LIGHT_LED_PIN, led_pwm_channel);

  pinMode(PUMP_IN2, OUTPUT);
  digitalWrite(PUMP_IN2, LOW);

  pinMode(FAN_IN2, OUTPUT);
  digitalWrite(FAN_IN2, LOW);

  pumpOff();
  fanOff();
  lightOff();
}

void loop() {





  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println("DHT센서 값 읽기 실패!");
    delay(1000);
    return;
  }

  soil_raw = analogRead(SOIL_ADC_PIN);
  ldr_raw  = analogRead(LDR_ADC_PIN);

  psoil = map(soil_raw, 4095, 0, 0, 100);
  psoil = constrain(psoil, 0, 100);

  ledval = map(ldr_raw, 0, 4095, 250, 0);
  ledval = constrain(ledval, 0, 255);

  pledval = map(ledval, 0, 255, 0, 100);

  // LCD 출력
  lcd.setCursor(0,0);
  lcd.print("M: "); lcd.print(psoil); lcd.print("%   ");

  lcd.setCursor(8,0);
  lcd.print("D: "); lcd.print(pledval); lcd.print("ph  ");

  lcd.setCursor(0,1);
  lcd.print("T: "); lcd.print((int)t); lcd.print("C   ");

  lcd.setCursor(8,1);
  lcd.print("H: "); lcd.print((int)h); lcd.print("%   ");

  Serial.print("수분: "); Serial.print(psoil);
  Serial.print("  조도: "); Serial.print(pledval);
  Serial.print("  온도: "); Serial.print(t);
  Serial.print("  습도: "); Serial.println(h);

  delay(1000);

  if (psoil < 20) {
    pumpOn(220);
    fanOff();
    delay(5000);
    pumpOff();
  }

  if (t >= 20 || h >= 70) {
    fanOn(220);
    pumpOff();
    delay(5000);
    fanOff();
  }

  if (pledval > 60) {
    lightOn(ledval);
  } else {
    lightOff();
  }
}
