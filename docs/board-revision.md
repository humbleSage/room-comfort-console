# Board revision

## Board identity

- Manufacturer/family: LCDWIKI E32R28T / E32N28T
- MCU module: ESP32-WROOM-32E
- Display controller: ILI9341
- Display resolution: 240 × 320
- Touch: resistive touch controller
- Flash size: 4 MB

## Onboard peripheral and GPIO inventory

| Peripheral | Interface / bus | Signals and GPIOs | Exposed externally? |
|---|---|---|---|
| ILI9341 LCD | SPI2 / HSPI | SCK GPIO14, MOSI GPIO13, MISO GPIO12, CS GPIO15, DC/RS GPIO2 | No, wired to onboard LCD |
| LCD reset | ESP32 enable/reset | EN | No, shared with ESP32 reset |
| LCD backlight | Digital output / PWM | BL GPIO21, active high | No, wired to onboard backlight |
| Resistive touch | Separate SPI bus | SCK GPIO25, DIN/MOSI GPIO32, DOUT/MISO GPIO39, CS GPIO33, IRQ GPIO36 | No, wired to onboard touch controller |
| RGB LED | Digital output / PWM | Red GPIO22, Green GPIO16, Blue GPIO17 | No, onboard LED |
| MicroSD card | SPI3 / VSPI | SCK GPIO18, MOSI GPIO23, MISO GPIO19, CS GPIO5 | Partly: GPIO18, GPIO19, and GPIO23 also appear on the SP1 connector; GPIO5 does not |
| Battery monitor | ADC input | BAT_ADC GPIO34 | No, connected to onboard battery measurement circuit |
| Audio enable | Digital output | GPIO4, active low | No, connected to onboard audio circuit |
| Audio output | DAC | GPIO26 | Indirectly available through speaker connector; not exposed as raw GPIO |
| BOOT button | Digital input / boot strap | GPIO0 | Button only |
| RESET button | Reset / enable | EN | Button only |
| UART0 | UART | RX0 GPIO3, TX0 GPIO1 | Yes, exposed on UART connector with 5V and GND |
| USB-C | Power and programming | No application GPIO | Yes, connector |
| Battery connector | Power | No application GPIO | Yes, connector |
| Speaker connector | Analog audio output | Routed from GPIO26 DAC through audio circuitry | Yes, audio output only |
| SP1 expansion connector | SPI | MOSI GPIO23, MISO GPIO19, SCK GPIO18, CS GPIO27 | Yes |
| 3-pin expansion connector | GPIO / power | GPIO35, 3.3 V, GND | Yes |