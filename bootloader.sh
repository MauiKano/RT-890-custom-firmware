# 1. Den Bootloader-Klon kompilieren
arm-none-eabi-gcc -mcpu=cortex-m4 -nostartfiles -Wl,-T,bootloader.ld bootloader.c bsp/crm.o bsp/gpio.o -o bootloader.elf

# 2. Den Bootloader bitgenau auf exakt 5120 Bytes auffüllen (Padded mit 0xFF)
arm-none-eabi-objcopy -O binary --pad-to=0x00001400 --gap-fill=0xFF bootloader.elf bootloader_padded.bin

# 3. Den 5-KB Bootloader und deine originale, unveränderte firmware.bin verheiraten
cat bootloader_padded.bin firmware.bin > rt890_factory_clone.bin
