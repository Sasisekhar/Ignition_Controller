#ifndef GENERATOR_HPP_
#define GENERATOR_HPP_

#include "cadmium/modeling/devs/atomic.hpp"
#include <iostream>
#include <limits>

using namespace cadmium;


struct generatorState {
    // you can have as many state variables as you want/ need

    explicit generatorState() {}
};

#ifndef NO_LOGGING
std::ostream& operator<<(std::ostream& out, const generatorState& state) {
    out << "{pulse: true}";
    return out;
}
#endif

class generator : public Atomic<generatorState> {
public:
    // Declare your ports here
    Port<bool> encoder;

    generator(const std::string id)
        : Atomic<generatorState>(id, generatorState()) {
        // Constructor of your atomic model. Initialize ports here.
        encoder = addOutPort<bool>("encoder");
    }

    // inernal transition
    void internalTransition(generatorState& state) const override {
        // your internal transition function goes here
    }

    // external transition
    void externalTransition(generatorState& state, double e) const override {
        // your external transition function hoes here
    }

    // output function
    void output(const generatorState& state) const override {
        // your output function goes here
        encoder->addMessage(true);
    }

    // time_advance function
    [[nodiscard]] double timeAdvance(const generatorState& state) const override {
        return .005;
    }
};

#endif // GENERATOR_HPP_
