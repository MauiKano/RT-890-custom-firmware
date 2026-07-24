#include <stdint.h>

// Prototyp deklarieren
void Bootloader_Main(void);

// DIE HARDWARE-VEKTORTABELLE: Zwingend an Adresse 0x08000000 platziert
__attribute__((section(".text.isr"), used))
const uint32_t boot_vector[] = {
    0x20004000,                  // 1. Initialer Stack-Pointer (16K RAM)
    (uint32_t)&Bootloader_Main   // 2. Reset-Vektor (Einsprungadresse)
};

// --- Artery AT32F421 Hardware-Register-Basisadressen ---
#define CRM_BASE          0x40021000
#define GPIOC_BASE        0x40020800
#define GPIOF_BASE        0x40021400

#define CRM_APB2EN        (*(volatile uint32_t*)(CRM_BASE + 0x14)) // Verwende APB2EN_OFFSET

#define GPIOC_MODER       (*(volatile uint32_t*)(GPIOC_BASE + 0x00))
#define GPIOC_PUPDR       (*(volatile uint32_t*)(GPIOC_BASE + 0x0C))
#define GPIOC_IDR         (*(volatile uint32_t*)(GPIOC_BASE + 0x10))

#define GPIOF_MODER       (*(volatile uint32_t*)(GPIOF_BASE + 0x00))
#define GPIOF_ODR         (*(volatile uint32_t*)(GPIOF_BASE + 0x14))

#define FIRMWARE_START_ADDR 0x08001400

void CRM_Init(void);

void Bootloader_Main(void)
{
    // Hardware-Takt aktivieren (Bits 2 und 5 im APB2EN)
    CRM_APB2EN |= (1 << 2) | (1 << 5);

    // Tasten als Eingang mit Pull-Up
    GPIOC_MODER &= ~((3 << 8) | (3 << 10));
    GPIOC_PUPDR &= ~((3 << 8) | (3 << 10));
    GPIOC_PUPDR |=  ((1 << 8) | (1 << 10));

    // Grüne LED als Ausgang
    GPIOF_MODER &= ~(3 << 0);
    GPIOF_MODER |=  (1 << 0);

    // ZWEI-TASTEN-ABFRAGE (Gegen Masse gezogen = 0)
    if (((GPIOC_IDR & (1 << 4)) == 0) && ((GPIOC_IDR & (1 << 5)) == 0))
    {
        GPIOF_ODR |= (1 << 0); // Grüne LED an!

        void (*SysMemBootJump)(void);
        SysMemBootJump = (void (*)(void)) (*((uint32_t *) 0x1FFFAC04));
        
        __asm__ volatile ("msr msp, %0" : : "r" (*((uint32_t *) 0x1FFFAC00)) : );
        SysMemBootJump();
        while(1); 
    }

    // Sprung zur Firmware ab 0x08001400 [2.1]
    uint32_t jump_address = *(volatile uint32_t*)(FIRMWARE_START_ADDR + 4);
    void (*Firmware_Jump)(void) = (void (*)(void))jump_address;

    __asm__ volatile ("msr msp, %0" : : "r" (*(volatile uint32_t*)FIRMWARE_START_ADDR) : );
    Firmware_Jump();
}
