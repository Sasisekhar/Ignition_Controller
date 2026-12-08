/*
 * 120 MHz system clock for the STM32L4S5, register level (no HAL).
 *
 * Preferred: LSE crystal -> MSI 48 MHz in PLL mode -> PLL /6 *30 /2 = 120 MHz.
 * Fallback:  HSI16                                -> PLL /4 *60 /2 = 120 MHz.
 *
 * Follows the reference manual (RM0432): boost mode before raising the
 * frequency, flash wait states before switching, and AHB at /2 for at least
 * 1 us around the switch to a frequency above 80 MHz.
 */

#include "clock_config.h"
#include "stm32l4xx.h"

/* LSE start-up can take up to ~2 s. Each poll is a few cycles at 4 MHz, so this
 * gives the crystal roughly 3-4 s before falling back to HSI16. */
#define LSE_TIMEOUT_POLLS 2000000u

/** Starts the LSE crystal. @return 1 once it runs, 0 on timeout. */
static int lse_start(void) {
    /* The LSE lives in the backup domain, which is write-protected after reset. */
    PWR->CR1 |= PWR_CR1_DBP;
    (void)PWR->CR1;

    if (RCC->BDCR & RCC_BDCR_LSERDY) {
        return 1; /* still running from before the reset (backup domain kept) */
    }
    if (!(RCC->BDCR & RCC_BDCR_LSEON)) {
        /* Drive strength can only be changed while the LSE is off. Medium-high
         * starts the crystal more reliably than the default low drive. */
        RCC->BDCR = (RCC->BDCR & ~RCC_BDCR_LSEDRV) | RCC_BDCR_LSEDRV_1;
        RCC->BDCR |= RCC_BDCR_LSEON;
    }
    for (volatile uint32_t i = 0; i < LSE_TIMEOUT_POLLS; i++) {
        if (RCC->BDCR & RCC_BDCR_LSERDY) {
            return 1;
        }
    }
    return 0;
}

int clock_config_120mhz(void) {
    /* 1. Voltage: Range 1 (the reset default) in boost mode, required above 80 MHz. */
    RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;
    (void)RCC->APB1ENR1;
    PWR->CR1 = (PWR->CR1 & ~PWR_CR1_VOS) | PWR_CR1_VOS_0; /* Range 1 */
    while (PWR->SR2 & PWR_SR2_VOSF) {
    }
    PWR->CR5 &= ~PWR_CR5_R1MODE; /* 0 = boost */

    /* 2. Flash: 5 wait states (needed at 120 MHz, valid at any lower frequency),
     *    plus prefetch and caches. Read back so the latency is active first. */
    FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY) | FLASH_ACR_LATENCY_5WS | FLASH_ACR_PRFTEN |
                 FLASH_ACR_ICEN | FLASH_ACR_DCEN;
    while ((FLASH->ACR & FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_5WS) {
    }

    /* 3. PLL input. The PLL must be off while it is reconfigured. */
    RCC->CR &= ~RCC_CR_PLLON;
    while (RCC->CR & RCC_CR_PLLRDY) {
    }

    const int lse_locked = lse_start();
    uint32_t pllcfgr;

    if (lse_locked) {
        /* MSI (the current system clock) to 48 MHz, then lock it to the LSE. */
        RCC->CR = (RCC->CR & ~RCC_CR_MSIRANGE) | RCC_CR_MSIRANGE_11 | RCC_CR_MSIRGSEL;
        while (!(RCC->CR & RCC_CR_MSIRDY)) {
        }
        RCC->CR |= RCC_CR_MSIPLLEN;

        /* 48 MHz / 6 = 8 MHz in, * 30 = 240 MHz VCO, / 2 = 120 MHz. */
        pllcfgr = RCC_PLLCFGR_PLLSRC_MSI | ((6u - 1u) << RCC_PLLCFGR_PLLM_Pos) |
                  (30u << RCC_PLLCFGR_PLLN_Pos);
    } else {
        RCC->CR |= RCC_CR_HSION;
        while (!(RCC->CR & RCC_CR_HSIRDY)) {
        }

        /* 16 MHz / 4 = 4 MHz in, * 60 = 240 MHz VCO, / 2 = 120 MHz. */
        pllcfgr = RCC_PLLCFGR_PLLSRC_HSI | ((4u - 1u) << RCC_PLLCFGR_PLLM_Pos) |
                  (60u << RCC_PLLCFGR_PLLN_Pos);
    }

    /* 4. PLL on, R output (/2: PLLR bits = 00) enabled. */
    RCC->PLLCFGR = pllcfgr | (0u << RCC_PLLCFGR_PLLR_Pos) | RCC_PLLCFGR_PLLREN;
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY)) {
    }

    /* 5. Switch SYSCLK to the PLL with AHB at /2 (60 MHz), APB1/APB2 at /1. */
    RCC->CFGR = (RCC->CFGR & ~(RCC_CFGR_SW | RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2)) |
                RCC_CFGR_SW_PLL | RCC_CFGR_HPRE_DIV2;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {
    }

    /* 6. Stay at /2 for at least 1 us (this loop is longer), then full speed. */
    for (volatile uint32_t i = 0; i < 100u; i++) {
    }
    RCC->CFGR &= ~RCC_CFGR_HPRE; /* AHB /1 = 120 MHz */

    /* 7. Let CMSIS (and STM32clock) know. */
    SystemCoreClockUpdate();
    return lse_locked;
}
