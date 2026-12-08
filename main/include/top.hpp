#ifndef SAMPLE_TOP_HPP
#define SAMPLE_TOP_HPP

#include "ICU.hpp"
#include "LED.hpp"
#include "cadmium/modeling/devs/coupled.hpp"
#include "generator.hpp"

using namespace cadmium;

// LED pin per platform (see LED.hpp for the numbering).
#ifdef STM32_PLATFORM
#define LED_PIN_NUM 5  // PA5: LED1 on the B-L4S5I-IOT01A
#else
#define LED_PIN_NUM 15 // GPIO15 on the ESP32-S3 (ignored on the host)
#endif

struct top_coupled : public Coupled {

    /**
     * Constructor function for the top model.
     * @param id ID of the top model.
     */
    top_coupled(const std::string& id) : Coupled(id) {
        auto ICU = addComponent<ignition_control_unit>("ICU");
        auto encoder = addComponent<generator>("encoder");
        auto led = addComponent<LED>("LED", LED_PIN_NUM);

        addCoupling(encoder->encoder, ICU->enc_pulse);
        addCoupling(ICU->coil, led->in);
    }
};

#endif
