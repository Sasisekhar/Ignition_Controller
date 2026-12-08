#ifndef LED_HPP_
#define LED_HPP_

/*
 * LED output model: drives a GPIO pin from the value on its input port.
 *
 * Pin numbering (the pin_num constructor argument):
 *  - ESP32:  GPIO number (e.g. 15 = GPIO15).
 *  - STM32:  port_index * 16 + pin, with port A = 0, B = 1, ... I = 8.
 *            PA5 = 5 (LED1 on the B-L4S5I-IOT01A), PB14 = 1 * 16 + 14 = 30 (LED2).
 *  - Host:   ignored (only the model state changes).
 */

#include "cadmium/modeling/devs/atomic.hpp"
#include <cstdint>
#include <iostream>
#include <limits>

#ifdef ESP_PLATFORM
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#elif defined(STM32_PLATFORM)
#include "stm32l4xx.h"
#endif

using namespace cadmium;

struct LEDState {
    // you can have as many state variables as you want/ need
    bool lit;

    explicit LEDState() : lit(false) {}
};

#ifndef NO_LOGGING
std::ostream& operator<<(std::ostream& out, const LEDState& state) {
    out << "{lit: " << state.lit << "}";
    return out;
}
#endif

class LED : public Atomic<LEDState> {
public:
    // Declare your ports here
    Port<bool> in;

private:
#ifdef ESP_PLATFORM
    gpio_num_t LED_PIN;
#elif defined(STM32_PLATFORM)
    GPIO_TypeDef* LED_PORT; //!< GPIOA, GPIOB, ...
    uint32_t LED_MASK;      //!< 1 << pin

    //! GPIO ports are 0x400 apart on AHB2 (GPIOA = 0x48000000, GPIOB = 0x48000400, ...).
    static GPIO_TypeDef* portFromPinNum(int pin_num) {
        return reinterpret_cast<GPIO_TypeDef*>(GPIOA_BASE + (pin_num / 16) * (GPIOB_BASE - GPIOA_BASE));
    }
#endif

    //! Drives the pin. Does nothing on the host.
    void writePin(bool level) const {
#ifdef ESP_PLATFORM
        gpio_set_level(LED_PIN, level);
#elif defined(STM32_PLATFORM)
        // BSRR: low 16 bits set pins, high 16 bits reset them. One atomic write, no read-modify-write.
        LED_PORT->BSRR = level ? LED_MASK : (LED_MASK << 16);
#else
        (void)level;
#endif
    }

public:
    LED(const std::string id, int pin_num)
        : Atomic<LEDState>(id, LEDState())
#ifdef ESP_PLATFORM
          ,
          LED_PIN(static_cast<gpio_num_t>(pin_num))
#elif defined(STM32_PLATFORM)
          ,
          LED_PORT(portFromPinNum(pin_num)), LED_MASK(1u << (pin_num % 16))
#endif
    {
        // Constructor of your atomic model. Initialize ports here.
        in = addInPort<bool>("in");

#ifdef ESP_PLATFORM
        gpio_reset_pin(LED_PIN);
        gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);
#elif defined(STM32_PLATFORM)
        const uint32_t port_index = pin_num / 16;
        const uint32_t pin = pin_num % 16;

        // Clock the GPIO port (GPIOAEN is bit 0, GPIOBEN bit 1, ...), then read back
        // so the clock is running before the port registers are touched.
        RCC->AHB2ENR |= (RCC_AHB2ENR_GPIOAEN << port_index);
        (void)RCC->AHB2ENR;

        LED_PORT->BSRR = LED_MASK << 16;                  // start low (LED off)
        LED_PORT->OTYPER &= ~LED_MASK;                    // push-pull
        LED_PORT->OSPEEDR &= ~(3u << (pin * 2));          // low speed is plenty for an LED
        LED_PORT->PUPDR &= ~(3u << (pin * 2));            // no pull-up / pull-down
        LED_PORT->MODER = (LED_PORT->MODER & ~(3u << (pin * 2))) | (1u << (pin * 2)); // output
#else
        (void)pin_num;
#endif
    }

    // inernal transition
    void internalTransition(LEDState& state) const override {
        // your internal transition function goes here
    }

    // external transition
    void externalTransition(LEDState& state, double e) const override {
        // your external transition function hoes here
        if (!in->getBag().empty()) {
            state.lit = in->getBag().back();
            writePin(state.lit);
        }
    }

    // output function
    void output(const LEDState& state) const override {
        // your output function goes here
    }

    // time_advance function
    [[nodiscard]] double timeAdvance(const LEDState& state) const override {
        return std::numeric_limits<double>::infinity();
    }
};

#endif // LED_HPP_
