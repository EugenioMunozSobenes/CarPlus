/**
 * @file CorMeteorology.cpp
 * @brief Displays real time weather information.
 *          in the electronic design implements the BMP280 and AM2320 sensors.
 * @version 1.0
 * @author ICI/INF Eugenio Muñoz Sobenes
 * @Contact: eugeniomunozsobenes@gmail.com
 * @date 2024-03-01
 */
#include "CorMeteorology/CorMeteorology.h"
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>
#include <AM2320.h>
#include "CorU8G2/CorU8G2.h"
#include "CorMeteorology.h"

CorMeteorology::CorMeteorology(CorU8G2 *pantalla) : oled(*pantalla), th(&Wire)
{
}
void CorMeteorology::begin(void)
{
    if (!bmp.begin(_BMP_I2C_ADDRESS))
    {
        Serial.println(F("BMP280 no responde en 0x76, probando 0x77..."));
        if (!bmp.begin(_BMP_I2C_ADDRESS_ALT))
            Serial.println(F("BMP280 no encontrado en el bus Wire"));
    }
    bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,     /* Mode of operation */
                    Adafruit_BMP280::SAMPLING_X2,     /* Temp. oversampling */
                    Adafruit_BMP280::SAMPLING_X16,    /* Presion oversampling */
                    Adafruit_BMP280::FILTER_X16,      /* Filtering */
                    Adafruit_BMP280::STANDBY_MS_500); /* Tiempo Standby. */
}
void CorMeteorology::readAndShow(void)
{
    read();
    // if (previousData.altitude != data.altitude || previousData.humidity != data.humidity || previousData.pressure != data.pressure || previousData.temperature != data.temperature)
    {
        show();
        previousData.altitude = data.altitude;
        previousData.humidity = data.humidity;
        previousData.pressure = data.pressure;
        previousData.temperature = data.temperature;
    }
}
void CorMeteorology::read(void)
{
    // The AM2320 must not be read more often than every 2 s (datasheet);
    // between reads the last good values are kept.
    if (_lastThRead == 0 || millis() - _lastThRead >= _AM2320_MIN_INTERVAL_MS)
    {
        _lastThRead = millis();
        switch (th.Read())
        {
        case 2:
            Serial.println(F(" CRC failed"));
            _thOk = false;
            break;
        case 1:
            Serial.println(F(" Sensor offline"));
            _thOk = false;
            break;
        case 0:
            // GOOD!!!
            data.humidity = th.Humidity;
            data.temperature = th.cTemp;
            _thOk = true;
            break;
        }
    }
    data.altitude = bmp.readAltitude(1021);
    data.pressure = bmp.readPressure() / 100.0F; // Pa -> hPa
}
void CorMeteorology::dataSetZero(void)
{
    data.altitude = data.humidity = data.pressure = data.temperature = 0;
}
void CorMeteorology::show(void)
{
    // Layout
    oled.u8g2.clearBuffer();
    oled.u8g2.setFontMode(1); // Transparent
    oled.u8g2.setFont(u8g2_font_squeezed_r7_tr);
    oled.displayCenterText(oled.lcdData.xPos25, 8, "Temperature  C");
    oled.displayCenterText(oled.lcdData.xPos75, 8, "Humedity  %");
    oled.displayCenterText(oled.lcdData.xPos25, oled.lcdData.yPos50 + 8, "Bar pressure  hPa");
    oled.displayCenterText(oled.lcdData.xPos75, oled.lcdData.yPos50 + 8, "Altitude  m");
    oled.u8g2.drawLine(0, oled.lcdData.yPos50 - 1, oled.lcdData.xPos100, oled.lcdData.yPos50 - 1);
    oled.u8g2.drawLine(oled.lcdData.xPos50, 0, oled.lcdData.xPos50, oled.lcdData.yPos100);

    // Show data
    oled.u8g2.setFont(u8g2_font_9x18B_mf);
    oled.displayCenterText(oled.lcdData.xPos25, oled.lcdData.yPos50 - 6, (String(data.temperature, 1) + "\xB0").c_str());
    oled.displayCenterText(oled.lcdData.xPos75, oled.lcdData.yPos50 - 6, String(data.humidity, 1).c_str());
    oled.displayCenterText(oled.lcdData.xPos25, oled.lcdData.yPos100 - 6, String(data.pressure, 0).c_str());
    oled.displayCenterText(oled.lcdData.xPos75, oled.lcdData.yPos100 - 6, String(data.altitude, 0).c_str()); // default: 1013.25
    if (!_thOk)
    {
        oled.u8g2.setFont(u8g2_font_5x7_tf);
        oled.u8g2.drawStr(0, 8, "!");
    }
    oled.u8g2.sendBuffer();
}
