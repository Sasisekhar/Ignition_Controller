#ifndef STM32_CLOCK_CONFIG_H
#define STM32_CLOCK_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Switches the STM32L4S5 from the 4 MHz reset clock to 120 MHz (SYSCLK, AHB,
 * APB1 and APB2 all at 120 MHz) and updates SystemCoreClock.
 *
 * Clock source, in order of preference:
 *  1. MSI at 48 MHz locked to the 32.768 kHz LSE crystal (X2 on the
 *     B-L4S5I-IOT01A), "MSI PLL mode". Crystal accuracy, tens of ppm.
 *  2. HSI16, if the LSE crystal doesn't start within a few seconds.
 *     Factory-trimmed RC oscillator, only about +-1%.
 *
 * Call once, at the start of main(), before anything that depends on the clock
 * (STM32clock reads SystemCoreClock when it is created).
 *
 * @return 1 if the clock is locked to the LSE crystal, 0 if it fell back to HSI16.
 */
int clock_config_120mhz(void);

#ifdef __cplusplus
}
#endif

#endif // STM32_CLOCK_CONFIG_H
