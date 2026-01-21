#include "pico/stdlib.h"
#include "hardware/timer.h"

#include "wifi/ApScan.hpp"
#include "gpio/Output.hpp"
#include "gpio/Input.hpp"
#include "pwm/Servo.hpp"
#include "pwm/Output.hpp"
#include "Macros.hpp"

#define SSID "_____jeremy_phone_____"

#define SR04_TIMEOUT_US 30000

void toggleServo(Pwm::Servo &servo);

void blinkLedS(Gpio::Output &led, uint seconds = 10);

void trig(Gpio::Output &gpio, uint microSeconds = 10);

int main()
{
    const float CM_FROM_DOOR_EDGE = 15;
    const int MAX_TIME_FAIL = Wifi::ApScan::MAX_CONSECUTIVE_FAIL_SCANS + 1;

    stdio_init_all();
    sleep_ms(2000);

    Gpio::Input rx(27);
    gpio_pull_down(rx.gpio());
    Gpio::Output tx(26);
    Gpio::Output ledGreen(21);
    Gpio::Output ledYellow(19);

    Wifi::ApScan scanner(SSID);

    Pwm::Servo servo(0, 90, 1000, 2000, 28, 20000);

    tx.setLow();

    volatile bool echoStarted = false;
    volatile uint64_t startTime = time_us_64();
    volatile uint64_t endTime = time_us_64();

    rx.installCallbackHigh([&echoStarted, &startTime]()
                           {
        if(echoStarted)
        {
            return;
        }

        startTime = time_us_64();
        echoStarted = true; });

    rx.installCallbackLow([&echoStarted, &endTime]()
                          {
        if (!echoStarted)
        {
            return;
        }
        endTime = time_us_64(); });

    bool firstConnect = true;
    int consecutiveFailures = 0;

    MAIN_LOOP_START
    endTime = 0;
    startTime = 0;
    echoStarted = false;

    trig(tx);

    uint64_t echoLoopStart = time_us_64();
    while (time_us_64() - echoLoopStart < SR04_TIMEOUT_US)
    {
        Gpio::Input::runLoop();
    }

    uint64_t pulseWidthUs = endTime - startTime;
    double distanceCm = pulseWidthUs / 58.0f;
    if (distanceCm > CM_FROM_DOOR_EDGE)
    {
        ledYellow.setHigh();
    }
    else
    {
        ledYellow.setLow();
    }

    if (scanner.scan())
    {
        if (firstConnect || consecutiveFailures >= MAX_TIME_FAIL)
        {
            ledGreen.setHigh();
            toggleServo(servo);
            blinkLedS(ledYellow);
            firstConnect = false;
        }
        consecutiveFailures = 0;
    }
    else
    {
        if (consecutiveFailures > MAX_TIME_FAIL)
        {
            sleep_ms(200);
            continue;
        }

        if (++consecutiveFailures == MAX_TIME_FAIL && !firstConnect)
        {
            ledGreen.setLow();
            toggleServo(servo);
            blinkLedS(ledYellow);
        }
    }
    sleep_ms(200);
    MAIN_LOOP_END

    return 0;
}

void toggleServo(Pwm::Servo &servo)
{
    servo.setAngle(45);
    sleep_ms(200);
    servo.setAngle(0);
}

void blinkLedS(Gpio::Output &led, uint seconds)
{
    for (int flashTime = 1; flashTime <= seconds; flashTime++)
    {
        led.setHigh();
        sleep_ms(500);
        led.setLow();
        sleep_ms(500);
    }
}

void trig(Gpio::Output &gpio, uint microSeconds)
{
    gpio.setHigh();
    sleep_us(microSeconds);
    gpio.setLow();
}
