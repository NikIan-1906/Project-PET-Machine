#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x20, 16, 2);

#define STEP 3
#define DIR 2
#define TEMP A2
#define BUTTONS A3
#define TR 5
#define STEPS_PER_ROTATION 200
#define SPEED 117

#include <GyverStepper.h>
GStepper<STEPPER2WIRE> stepper(STEPS_PER_ROTATION, STEP, DIR);

uint16_t tmp[10] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
int16_t speed = 0;
uint32_t tmr = millis();
bool show = false;
bool stt = false;
uint16_t t_set = 220;

float getTempCelsius() {
  for(int i = 8; i >= 0; i--){
    tmp[i+1] = tmp[i];
  }
  tmp[0] = analogRead(TEMP);
  double avg = 0;
  for(int i = 0; i < 10; i++) avg += tmp[i];
  double Va = (avg/10.0)*(5.0/1023.0);
  return 1/(1/298.15+log(4700 * Va / (5.0-Va)/100000.0)/4267.0)-273.15;
}

float convertSpeed(int16_t spd) {
  return (spd/STEPS_PER_ROTATION)*1,722062;
}

uint8_t getButton() {
  uint8_t b = 0;
  uint8_t a = analogRead(BUTTONS);
  uint8_t f[5] = {30, 40, 50, 80, 120};
  for(int i = 0; i < 5; i++) if(a > f[i]) b++;
  return b;
}

void step() {
  digitalWrite(STEP, 1);
  delay(10);
  digitalWrite(STEP, 0);
}

void showMenu(bool temp) {
  lcd.clear();
  lcd.home();
  temp? lcd.print("  TMP  ") : lcd.print("  SPD  ");
  lcd.print("    SET  ");
  lcd.setCursor(0, 1);
  lcd.print(" ");
  uint16_t t = temp?getTempCelsius():(getTempCelsius()<180)?0:speed;
  if(t < 100.0 && temp) lcd.print(" ");
  lcd.print(t);
  temp?lcd.print("\xDF""C  "):lcd.print("mm/s ");

  lcd.print("  ");
  t = temp?t_set:speed;
  if(t < 100.0) lcd.print(" ");
  lcd.print(t);
  temp?lcd.print("\xDF""C  "):lcd.print("mm/s");
  tmr = millis();
  show = !show;
}

void setup() {
  Serial.begin(112500);
  lcd.init();  
  lcd.backlight();  
  lcd.setCursor(0, 0);  
  lcd.print("PET-Machine");  
  lcd.setCursor(0, 1);  
  lcd.print("Loading...");
  for(int i = 0; i < 10; i++) tmp[i] = analogRead(TEMP);
  pinMode(STEP, OUTPUT);
  pinMode(DIR, OUTPUT);
  pinMode(TR, OUTPUT);
  stepper.setRunMode(KEEP_SPEED);
  stepper.setSpeed(SPEED*speed);
}

uint32_t t2 = millis();
void loop() {
  stepper.tick();
  if(getButton() > 0) {
    delay(10);
    int button = getButton(); // фиксируем кнопку ДО обработки

    // Проверка: кнопка всё ещё нажата тем же значением (защита от дребезга)
    if (button > 0 && getButton() == button) {
      switch (getButton()) {
        case 1: {
          t_set--;
          showMenu(true);
          break;
        }
        case 3: {
          t_set++;
          showMenu(true);
          break;
        }
        case 2: {
          speed -= (speed!=0);
          showMenu(false);
          stepper.setSpeed(SPEED*speed);
          break;
        }
        case 5: {
          speed++;
          showMenu(false);
          stepper.setSpeed(SPEED*speed);
          break;
        }
        case 4: t_set = 100;
        default: break;
      }
      // Надёжное ожидание ОТПУСКАНИЯ именно этой кнопки
      while (getButton() == button) {
        delay(5); // короткая задержка для снижения нагрузки на ЦП
      }
      
      // Финальный антидребезг после отпускания
      delay(50);
    } else {
      // Если состояние кнопки изменилось за время антидребезга — просто ждём отпускания
      while (getButton() > 0) {
        delay(5);
      }
      delay(50);
    }
  }
  if (millis() - tmr > 3000) showMenu(show);
  digitalWrite(TR, 1);
  if (t_set - getTempCelsius() < 0) digitalWrite(TR, 0);
  Serial.println(t_set - getTempCelsius() < 10);
}