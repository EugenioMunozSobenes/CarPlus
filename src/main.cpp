/**
 * @file main.cpp
 * @brief 4x4 travel support information panel.
 *       The main microcontroller for the sensor orchestration is the ESP32.
 * @see https://www.espressif.com/
 * @version 1.0
 * @author ICI/INF Eugenio Muñoz Sobenes
 * @Contact: eugeniomunozsobenes@gmail.com
 * @date 2024-03-01
 */
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <ezButton.h>
#include <Preferences.h>
#include "CorU8G2/CorU8G2.h"
#include "CorMPU6050/CorMPU6050.h"
#include "CorDS3231/CorDS3231.h"
#include "CorMeteorology/CorMeteorology.h"
#include "CorDYPLAYER/CorDYPLAYER.h"
#define _SDA 15    /* D15 */
#define _SCL 4     /* D4 */
#define _RED_LED 2 /* D2 */

/*==============================================*/
/* defines buttons and assigns them to the GPIO */
/*==============================================*/

#define _SHORT_PRESS_TIME 1000 // 1000 milliseconds
#define _LONG_PRESS_TIME 1000  // 1000 milliseconds
#define _DEBOUNCE_TIME 50      // set debounce time to 50 milliseconds
#define _NUMBER_THE_OPTIONS 4

uint8_t activeFunction = 1;
bool activeConfig = false;
unsigned long pressedTime = 0;
unsigned long releasedTime = 0;

ezButton buttonMenuMinus(13);     /* D13 1000*/
ezButton buttonMenuPlus(32);      /* D32 0001*/
ezButton buttonMenuSpeech(33);    /* D33 0010*/
ezButton buttonMenuConfigure(12); /* D12 0100*/

/*================*/
/* define sensors */
/*================*/

U8G2_ST7565_NHD_C12864_F_4W_SW_SPI u8g2(U8G2_R0, /* scl=D18*/ 18, /* si=D23*/ 23, /* cs=D5*/ 5, /* rs=D21*/ 21, /* rse=D19*/ 19);

CorU8G2 _Pantalla(&u8g2);
CorMPU6050 _Inclinometer(&_Pantalla);
CorDS3231 _Clock(&_Pantalla);
CorMeteorology _Metoro(&_Pantalla);
CorDYPLAYER _player;

unsigned long _SENSOR_SCAN_DELAY = 200;
unsigned long _LAST_TIME_MILLIS = 0;
unsigned long _LAST_TIME_MILLIS_ALERT = 0;
TwoWire WireI2C_B = TwoWire(1);
Preferences _prefs;

void startMessage()
{

   _Pantalla.u8g2.setFontMode(1); // Transparent
   _Pantalla.u8g2.setFont(u8g2_font_10x20_mr);
   _Pantalla.displayCenterText(_Pantalla.lcdData.xPos50, _Pantalla.lcdData.yPos50, "Welcome");

   _Pantalla.u8g2.setFont(u8g2_font_6x10_tf);
   _Pantalla.displayCenterText(_Pantalla.lcdData.xPos50, _Pantalla.lcdData.yPos75, "Carinfo v2.2");

   _Pantalla.u8g2.sendBuffer();
   _player.sayWelcome();
   delay(4000);
}

/*==============================================*/
/* lists the I2C devices found on a bus (debug) */
/*==============================================*/
void scanI2C(TwoWire &bus, const char *name)
{
   Serial.printf("Escaneando %s:", name);
   uint8_t found = 0;
   for (uint8_t addr = 1; addr < 127; addr++)
   {
      bus.beginTransmission(addr);
      if (bus.endTransmission() == 0)
      {
         Serial.printf(" 0x%02X", addr);
         found++;
      }
   }
   Serial.println(found ? "" : " ningun dispositivo");
}

/*================*/
/*    setup       */
/*================*/
void setup(void)
{
   // Add menu page to menu and set it as current

   Serial.begin(115200);
   Serial.println(F("CarPlus compilado " __DATE__ " " __TIME__));
   Wire.begin(_SDA, _SCL, 100000);  //(SDA=D15,SCL=D4) AM2320 admite max 100 kHz
   WireI2C_B.begin(26, 27, 100000); //(SDA=D26,SCL=D27)

   // Esperado en Wire: MPU6050 0x68, BMP280 0x76/0x77 (AM2320 0x5C duerme y puede no aparecer)
   // Esperado en WireI2C_B: DS3231 0x68, EEPROM AT24C32 0x57
   scanI2C(Wire, "Wire (D15/D4)");
   scanI2C(WireI2C_B, "WireI2C_B (D26/D27)");

   /*===========================*/
   /* initiates sensor services */
   /*===========================*/
   _Inclinometer.begin();
   _Clock.begin(&WireI2C_B);
   _Metoro.begin();
   _player.begin();

   _prefs.begin("carplus", false);
   int savedRoll = _prefs.getInt("alertRoll", _Inclinometer.alertRoll);
   int savedPitch = _prefs.getInt("alertPitch", _Inclinometer.alertPitch);
   if (savedRoll >= 5 && savedRoll <= 45 && savedPitch >= 5 && savedPitch <= 45)
   {
      _Inclinometer.setAlerts(savedRoll, savedPitch);
   }



   pinMode(_RED_LED, OUTPUT);
   digitalWrite(_RED_LED, 0);

   /*=========================*/
   /* configure buttons       */
   /*=========================*/

   buttonMenuMinus.setDebounceTime(_DEBOUNCE_TIME);
   buttonMenuPlus.setDebounceTime(_DEBOUNCE_TIME);
   buttonMenuSpeech.setDebounceTime(_DEBOUNCE_TIME);
   buttonMenuConfigure.setDebounceTime(_DEBOUNCE_TIME);

   startMessage();
}

/*=====================*/
/* says report         */
/*=====================*/
void sayReport()
{
   switch (activeFunction)
   {
   case 1:
      _Clock.readAndShow();
      _player.sayTheCurrentTime(_Clock.data.hour(), _Clock.data.minute());
      break;
   case 2:
      _Metoro.readAndShow();
      _player.sayTheTemperature(_Metoro.data.temperature);
      break;
   case 3:
      _Inclinometer.readAndShowCarForm();
      _player.sayTheRollInclination(_Inclinometer.mpuData.ang_x);
      _player.sayThePitchInclination(_Inclinometer.mpuData.ang_y);
      break;
   case 4:
      _Inclinometer.readAndShowFlightForm();
      _player.sayTheRollInclination(_Inclinometer.mpuData.ang_x);
      _player.sayThePitchInclination(_Inclinometer.mpuData.ang_y);
   }
   // Serial.println(activeFunction);
}
/*===========================*/
/* button event rutine       */
/*===========================*/
void buttonRutine(ezButton &button)
{
   button.loop();
   if (button.isPressed())
      pressedTime = millis();

   if (button.isReleased())
   {
      releasedTime = millis();
      long pressDuration = releasedTime - pressedTime;

      // SET CONFIG STATUS
      if (pressDuration > _LONG_PRESS_TIME && &button == &buttonMenuConfigure)
      {
         if (activeConfig == false)
         {
            _Clock._isConfig = true;
            _Inclinometer._isConfig = true;
            activeConfig = true;
            digitalWrite(_RED_LED, 1);
         }
         else
         {
            _Clock._isConfig = false;
            _Inclinometer._isConfig = false;
            activeConfig = false;
            digitalWrite(_RED_LED, 0);
         }
      }

      // BOTON CORTO EN MODO NORMAL
      if (activeConfig == false)
      {
         if (pressDuration < _SHORT_PRESS_TIME)
         {
            if (&button == &buttonMenuMinus && activeFunction > 1)
            {
               activeFunction--;
            }
            else if (&button == &buttonMenuPlus && activeFunction < _NUMBER_THE_OPTIONS)
            {
               activeFunction++;
            }
            else if (&button == &buttonMenuSpeech)
            {
               sayReport();
            }
         }
      }
      // BOTON CORTO EN MODO CONFIGURACION
      else
      {
         // Calibrate inclinometer
         if (activeFunction == 3 || activeFunction == 4)
         {
            if (&button == &buttonMenuSpeech)
            {
               _Inclinometer.selectNextAttribute();
            }
            if (&button == &buttonMenuMinus)
            {
               _Inclinometer.addAlertLimit(-1);
               _prefs.putInt("alertRoll", _Inclinometer.alertRoll);
               _prefs.putInt("alertPitch", _Inclinometer.alertPitch);
            }
            if (&button == &buttonMenuPlus)
            {
               _Inclinometer.addAlertLimit(1);
               _prefs.putInt("alertRoll", _Inclinometer.alertRoll);
               _prefs.putInt("alertPitch", _Inclinometer.alertPitch);
            }
         }
         // Ajust clock
         if (activeFunction == 1)
         {
            if (&button == &buttonMenuSpeech)
            {
               _Clock.selectNextAttribute();
            }
            if (&button == &buttonMenuMinus)
            {
               _Clock.add(-1);
            }
            if (&button == &buttonMenuPlus)
            {
               _Clock.add(1);
            }
         }
      }
   }
}
void readSensors()
{
   switch (activeFunction)
   {
   case 1:
      _Clock.readAndShow();
      break;
   case 2:
      _Metoro.readAndShow();
      break;
   case 3:
      _Inclinometer.readAndShowCarForm();
      break;
   case 4:
      _Inclinometer.readAndShowFlightForm();
      break;
   }
}
void checkAlertStatus()
{
   static unsigned long lastPitchAlert = 0;
   static unsigned long lastRollAlert = 0;
   static bool speakPitchNext = true;
   const unsigned long alertCooldown = _SENSOR_SCAN_DELAY * 60; // ~12s por tipo

   if ((millis() - _LAST_TIME_MILLIS_ALERT) > _SENSOR_SCAN_DELAY * 30)
   {
      bool pitchAlert = _Inclinometer.checkAlertPitch();
      bool rollAlert = _Inclinometer.checkAlertRoll();
      unsigned long now = millis();

      if (pitchAlert && rollAlert)
      {
         if (speakPitchNext && (now - lastPitchAlert > alertCooldown))
         {
            _player.sayThePitchInclination(_Inclinometer.mpuData.ang_y);
            lastPitchAlert = now;
            speakPitchNext = false;
         }
         else if (!speakPitchNext && (now - lastRollAlert > alertCooldown))
         {
            _player.sayTheRollInclination(_Inclinometer.mpuData.ang_x);
            lastRollAlert = now;
            speakPitchNext = true;
         }
         else if (now - lastPitchAlert > alertCooldown)
         {
            _player.sayThePitchInclination(_Inclinometer.mpuData.ang_y);
            lastPitchAlert = now;
            speakPitchNext = false;
         }
         else if (now - lastRollAlert > alertCooldown)
         {
            _player.sayTheRollInclination(_Inclinometer.mpuData.ang_x);
            lastRollAlert = now;
            speakPitchNext = true;
         }
      }
      else if (pitchAlert && (now - lastPitchAlert > alertCooldown))
      {
         _player.sayThePitchInclination(_Inclinometer.mpuData.ang_y);
         lastPitchAlert = now;
         speakPitchNext = false;
      }
      else if (rollAlert && (now - lastRollAlert > alertCooldown))
      {
         _player.sayTheRollInclination(_Inclinometer.mpuData.ang_x);
         lastRollAlert = now;
         speakPitchNext = true;
      }

      _LAST_TIME_MILLIS_ALERT = now;
   }
}

void loop(void)
{

   /*=========================*/
   /* Explore button event    */
   /*=========================*/
   buttonRutine(buttonMenuMinus);
   buttonRutine(buttonMenuPlus);
   buttonRutine(buttonMenuSpeech);
   buttonRutine(buttonMenuConfigure);

   /*===============================*/
   /* display on screen information */
   /*===============================*/
   long pressDuration = releasedTime;
   if ((millis() - _LAST_TIME_MILLIS) > _SENSOR_SCAN_DELAY) /*Sensor reading interval, non blocking delay*/
   {
      readSensors();
      checkAlertStatus();
      _LAST_TIME_MILLIS = millis();
   }
}