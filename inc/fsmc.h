#ifndef STM32H725_FMC_H
#define STM32H725_FMC_H

#include <stdint.h>

#define FMC_BASE 0x52004000UL

#define FMC_BCR1   (*(volatile uint32_t *)(FMC_BASE + 0x00))
#define FMC_BTR1   (*(volatile uint32_t *)(FMC_BASE + 0x04))
#define FMC_BWTR1  (*(volatile uint32_t *)(FMC_BASE + 0x104))

#ifndef RCC_BASE
#define RCC_BASE       0x58024400UL
#endif
#define RCC_AHB3ENR    (*(volatile uint32_t *)(RCC_BASE + 0xD4))

#define RCC_AHB3ENR_FMCEN (1U << 12)

/* BCR1 (RM0468) : SRAM 16-bit, extended mode, write enable, bank enabled. */
#define FMC_BCR_MBKEN   (1U << 0)
#define FMC_BCR_MTYP_SRAM (0U << 2)
#define FMC_BCR_MWID_16 (1U << 4)
#define FMC_BCR_WREN    (1U << 12)
#define FMC_BCR_EXTMOD  (1U << 14)
#define FMC_BCR1_FMCEN  (1U << 31)

/* Timings Ion N0110 (ns → cycles). */
static inline void fmc_init_n0110(uint32_t hclk_mhz)
{
    const auto ns_to_cycles = [hclk_mhz](uint32_t ns) -> uint32_t {
        return (ns * hclk_mhz) / 1000U + 1U;
    };

    RCC_AHB3ENR |= RCC_AHB3ENR_FMCEN;
    __asm volatile("dsb");
    __asm volatile("isb");

    FMC_BCR1 = 0;

    FMC_BCR1 =
        FMC_BCR_MBKEN |
        FMC_BCR_MTYP_SRAM |
        FMC_BCR_MWID_16 |
        FMC_BCR_WREN |
        FMC_BCR_EXTMOD;

    constexpr int tedge = 15;
    constexpr int twc = 66;
    constexpr int trcfm = 450;
    constexpr int twrl = 15;
    constexpr int trdlfm = 355;

    const uint32_t trdatast = trdlfm + tedge;
    const uint32_t twdatast = twrl + tedge;

    FMC_BTR1 =
        (ns_to_cycles(trcfm - trdatast) & 0xFU) |
        ((ns_to_cycles(trdatast) & 0xFFU) << 8);

    FMC_BWTR1 =
        ((ns_to_cycles(twc - twdatast) - 1U) & 0xFU) |
        ((ns_to_cycles(twdatast) & 0xFFU) << 8);

    FMC_BCR1 |= FMC_BCR1_FMCEN;
}

/* Valeurs mesurées dans le bootloader N0120 (0x08000000.bin) : BTR1 = 0x0000430F. */
static inline void fmc_init_bootloader(void)
{
    RCC_AHB3ENR |= RCC_AHB3ENR_FMCEN;
    __asm volatile("dsb");
    __asm volatile("isb");

    FMC_BCR1 = 0;

    FMC_BCR1 =
        FMC_BCR_MBKEN |
        FMC_BCR_MTYP_SRAM |
        FMC_BCR_MWID_16 |
        FMC_BCR_WREN |
        FMC_BCR_EXTMOD;

    FMC_BTR1  = 0x0000430FU;
    FMC_BWTR1 = 0x00000F0FU;

    FMC_BCR1 |= FMC_BCR1_FMCEN;
}

#endif
