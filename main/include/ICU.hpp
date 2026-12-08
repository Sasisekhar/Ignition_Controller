#ifndef IGNITION_CONTROL_UNIT_HPP_
#define IGNITION_CONTROL_UNIT_HPP_

#include "cadmium/modeling/devs/atomic.hpp"
#include <iostream>
#include <limits>

using namespace cadmium;

enum state_t { DELAY, DWELL, ARMED };
const double d_dwell = .002;
const double t_dwell = .002;

struct ignition_control_unitState {
    state_t ignition_state;
    double sigma;
    // you can have as many state variables as you want/ need

    explicit ignition_control_unitState()
        : ignition_state(state_t::ARMED), sigma(std::numeric_limits<double>::infinity()) {}
};

#ifndef NO_LOGGING
std::ostream& operator<<(std::ostream& out, const ignition_control_unitState& state) {
    out << "{ignition_state: ";
    switch (state.ignition_state) {
        case state_t::DELAY: {
            out << "DELAY, ";
            break;
        }
        case state_t::DWELL: {
            out << "DWELL, ";
            break;
        }
        case state_t::ARMED: {
            out << "ARMED, ";
            break;
        }
        default: {
            out << "ERR: INVALID STATE, ";
            break;
        }
    }
    out << "sigma: " << state.sigma << "}";
    return out;
}
#endif

class ignition_control_unit : public Atomic<ignition_control_unitState> {
public:
    // Declare your ports here
    Port<bool> enc_pulse;
    Port<bool> coil;

    ignition_control_unit(const std::string id)
        : Atomic<ignition_control_unitState>(id, ignition_control_unitState()) {
        // Constructor of your atomic model. Initialize ports here.
        enc_pulse = addInPort<bool>("enc_pulse");
        coil = addOutPort<bool>("coil");
    }

    // inernal transition
    void internalTransition(ignition_control_unitState& state) const override {
        // your internal transition function goes here
        switch (state.ignition_state) {
            case state_t::ARMED: { // Should never happen!
                std::cerr << "WTF, THIS HAPPENED?! (ARMED, d_int)" << std::endl;
                break;
            }
            case state_t::DELAY: {
                state.ignition_state = state_t::DWELL;
                state.sigma = t_dwell;
                break;
            }
            case state_t::DWELL: {
                state.ignition_state = state_t::ARMED;
                state.sigma = std::numeric_limits<double>::infinity();
                break;
            }
            default: { // Should never happen!
                std::cerr << "WTF, THIS HAPPENED?! (default, d_int)" << std::endl;
                break;
            }
        }
    }

    // external transition
    void externalTransition(ignition_control_unitState& state, double e) const override {
        // your external transition function hoes here
        if (!enc_pulse->getBag().empty()) {
            if (state.ignition_state == state_t::ARMED) {
                state.ignition_state = state_t::DELAY;
                state.sigma = d_dwell;
            } else {
                state.sigma -= e; // Don't do anything if d_ext happens when not in state ARMED
            }
        }
    }

    // output function
    void output(const ignition_control_unitState& state) const override {
        // your output function goes here
        switch (state.ignition_state) {
            case state_t::DELAY: {
                coil->addMessage(true);
                break;
            }
            case state_t::DWELL: {
                coil->addMessage(false);
                break;
            }
            default: { // Should not happen!
                std::cerr << "WTF, THIS HAPPENED?! (default, output)" << std::endl;
                break;
            }
        }
    }

    // time_advance function
    [[nodiscard]] double timeAdvance(const ignition_control_unitState& state) const override {
        return state.sigma;
    }
};

#endif // IGNITION_CONTROL_UNIT_HPP_
