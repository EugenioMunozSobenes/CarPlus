/**
 * @file CorMeteorology.cpp
 * @brief Displays real time weather information.
 *          in the electronic design implements the DYPLAYER module.
 * @version 1.0
 * @author ICI/INF Eugenio Muñoz Sobenes
 * @Contact: eugeniomunozsobenes@gmail.com
 * @date 2024-03-01
 */
#include "CorDYPLAYER/CorDYPLAYER.h"
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <HardwareSerial.h>
#include <memory>
HardwareSerial HwSerial(_HW_SERIAL);

CorDYPLAYER::CorDYPLAYER(void)
{
}
void CorDYPLAYER::begin(void)
{
    player = DY::Player(&HwSerial);
    // Arduino-ESP32 core 3.x moved the UART2 default pins to RX=GPIO4 / TX=GPIO25,
    // GPIO4 is the I2C SCL. Force the RX2/TX2 pins of the board first; the
    // player.begin() below keeps the pins already assigned to the UART.
    HwSerial.begin(9600, SERIAL_8N1, _DYPLAYER_RX_PIN, _DYPLAYER_TX_PIN);
    player.begin();

    // The module needs time after power-on (SD card init) before it answers.
    // -1 = Fail (no response: check TX/RX wiring, GND and UART mode switches)
    //  0 = Stopped, 1 = Playing, 2 = Paused
    int state = -1;
    for (int attempt = 0; attempt < 10 && state < 0; attempt++)
    {
        state = (int)player.checkPlayState();
        if (state < 0)
            delay(300);
    }
    Serial.printf("DYPlayer estado: %d\n", state);
    player.setVolume(30); // 100% Volume
}
/* Two digit file name "00".."99" (combination play only accepts 2 chars) */
String CorDYPLAYER::twoDigits(float value)
{
    long n = lround(fabs(value));
    if (n > 99)
        n = 99;
    char buf[3];
    snprintf(buf, sizeof(buf), "%02ld", n);
    return String(buf);
}
void CorDYPLAYER::sayWelcome(void)
{
    int i = 0;
    voicesBuffer[i++] = "79"; // WELCOME
    sendToDYPLAYER(i);
}
void CorDYPLAYER::sayTheRollInclination(float angle)
{
    int i = 0;
    voicesBuffer[i++] = _VOICE_ROLL_INCLINATOR; // Inclinación roll
    voicesBuffer[i++] = twoDigits(angle);
    voicesBuffer[i++] = _VOICE_GRADES; // grados
    sendToDYPLAYER(i);
}
void CorDYPLAYER::sayThePitchInclination(float angle)
{
    int i = 0;
    voicesBuffer[i++] = _VOICE_PITCH_INCLINATOR; // Inclinación pitch
    voicesBuffer[i++] = twoDigits(angle);
    voicesBuffer[i++] = _VOICE_GRADES; // grados
    sendToDYPLAYER(i);
}
void CorDYPLAYER::sayInclinometerReport(float roll, float pitch)
{
    sayTheRollInclination(roll);
    unsigned long start = millis();
    while (player.checkPlayState() == DY::PlayState::Playing)
    {
        if (millis() - start > 5000)
            break;
        delay(50);
    }
    delay(150);
    sayThePitchInclination(pitch);
}
void CorDYPLAYER::sayTheCurrentTime(uint8_t hour, uint8_t minute)
{
    int i = 0;
    voicesBuffer[i++] = twoDigits(hour);
    voicesBuffer[i++] = _VOICE_HOUR; // hora
    voicesBuffer[i++] = twoDigits(minute);
    voicesBuffer[i++] = _VOICE_MINUTES; // minutos
    sendToDYPLAYER(i);
}
void CorDYPLAYER::sayTheTemperature(float temperature)
{
    int i = 0;
    voicesBuffer[i++] = _VOICE_TEMPERATURE; // temperature
    voicesBuffer[i++] = twoDigits(temperature);
    voicesBuffer[i++] = _VOICE_GRADES; // grados
    sendToDYPLAYER(i);
}
void CorDYPLAYER::sayTheHumidity(float humedity)
{
}
void CorDYPLAYER::sayThePressure(float pressure)
{
}
void CorDYPLAYER::sendToDYPLAYER(int numberOfWords)
{
    char names[5][3];
    char *sounds[5];
    if (player.checkPlayState() == DY::PlayState::Playing)
        return;
    for (int i = 0; i < numberOfWords; i++)
    {
        strlcpy(names[i], voicesBuffer[i].c_str(), sizeof(names[i]));
        sounds[i] = names[i];
    }
    player.combinationPlay(sounds, numberOfWords);
}
