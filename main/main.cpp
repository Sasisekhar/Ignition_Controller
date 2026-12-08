#include <limits>
#include "include/top.hpp"

#ifdef STM32_PLATFORM
	#include "clock_config.h"
#endif

/*
There are 4 macros defined at compile time that change the behaviour of the simulation.
--> SIM_TIME: This macro, when defined, runs the simulation in simulation time. Else, the simulation runs at wall clock.
--> ESP_PLATFORM: When defined, the models are compiled for the ESP32 microcontroller.
--> STM32_PLATFORM: When defined, the models are compiled for the STM32L4S5 (bare metal).
    Neither ESP_PLATFORM nor STM32_PLATFORM: compiles for Linux/ Windows.
--> NO_LOGGING: When defined, prevents logging (maybe useful in embedded situations)
*/


#ifdef SIM_TIME
	#include "cadmium/simulation/root_coordinator.hpp"
#else
	#include "cadmium/simulation/rt_root_coordinator.hpp"
	#ifdef ESP_PLATFORM
		#include <cadmium/simulation/rt_clock/ESPclock.hpp>
	#elif defined(STM32_PLATFORM)
		#include <cadmium/simulation/rt_clock/STM32clock.hpp>
	#else
		#include <cadmium/simulation/rt_clock/chrono.hpp>
	#endif
#endif

#ifndef NO_LOGGING
	#include "cadmium/simulation/logger/stdout.hpp"
	#include "cadmium/simulation/logger/csv.hpp"
#endif

using namespace cadmium;

#if defined(STM32_PLATFORM) && !defined(SIM_TIME)
	// Timer interrupt used by STM32clock (TIM2). Exactly once in the whole program.
	CADMIUM_STM32CLOCK_IRQ_HANDLER()
#endif

extern "C" {
	#ifdef ESP_PLATFORM
		void app_main() //starting point for ESP32 code
	#else
		int main()		//starting point for STM32 and simulation code
	#endif
	{
		#ifdef STM32_PLATFORM
			// 120 MHz, locked to the LSE crystal, instead of the 4 MHz reset clock.
			// Must run before STM32clock is created: it reads SystemCoreClock.
			clock_config_120mhz();
		#endif

		auto model = std::make_shared<top_coupled> ("top");
		
		#ifdef SIM_TIME
			auto rootCoordinator = cadmium::RootCoordinator(model);
		#else
			#ifdef ESP_PLATFORM
				cadmium::ESPclock clock;
				auto rootCoordinator = cadmium::RealTimeRootCoordinator<cadmium::ESPclock<double>>(model, clock);
			#elif defined(STM32_PLATFORM)
				cadmium::STM32clock<double> clock;
				auto rootCoordinator = cadmium::RealTimeRootCoordinator<cadmium::STM32clock<double>>(model, clock);
			#else
				cadmium::ChronoClock clock;
				auto rootCoordinator = cadmium::RealTimeRootCoordinator<cadmium::ChronoClock<std::chrono::steady_clock>>(model, clock);
			#endif
		#endif

		#ifndef NO_LOGGING
		rootCoordinator.setLogger<STDOUTLogger>(";");
		#endif

		rootCoordinator.start();
		#if defined(ESP_PLATFORM) || defined(STM32_PLATFORM)
			rootCoordinator.simulate(std::numeric_limits<double>::infinity());
		#else
			rootCoordinator.simulate(5.0);
		#endif
		rootCoordinator.stop();	

		#ifndef ESP_PLATFORM
			return 0;
		#endif
	}
}
