
# ESP32-Based Automatic Vending Machine

An embedded systems project that implements an automatic vending machine using ESP32, coin-based payment detection, LCD interfacing, and stepper motor-based product dispensing.

## Features

- Coin-based payment system
- Three product selections: XL, XXL and XL+
- Automatic product dispensing
- Real-time balance monitoring
- 16x2 I2C LCD interface
- Buzzer notifications
- Payment timeout mechanism
- Three independent stepper motor controls

## Hardware Components

| Component | Quantity |
|---|---:|
| ESP32-WROOM-32 | 1 |
| ULN2003 Motor Driver | 3 |
| Stepper Motor | 3 |
| 16x2 I2C LCD | 1 |
| Coin Acceptor | 1 |
| Push Buttons | 3 |
| Buzzer | 1 |

## Software Requirements

- Arduino IDE
- ESP32 Arduino Core
- AccelStepper Library
- LiquidCrystal_I2C Library

## Product Pricing

| Product | Price |
|---|---:|
| XL | Rs. 5 |
| XXL | Rs. 15 |
| XL+ | Rs. 10 |

## Working Principle

1. The user inserts coins into the coin acceptor.
2. ESP32 detects the coin pulses through an interrupt.
3. The corresponding coin value is added to the balance.
4. The user selects a product using push buttons.
5. The system checks whether sufficient balance is available.
6. The corresponding stepper motor rotates to dispense the product.
7. The LCD displays the machine status and remaining balance.

## Repository Structure

- `ESP32_Vending_Machine.ino` - Main Arduino program
- `hardware/` - Hardware specifications
- `docs/` - Circuit diagrams and project photographs

## Future Improvements

- Mobile application integration
- Inventory monitoring
- Cashless payment support
- Improved payment validation
- Remote machine monitoring

## Author

Developed as an embedded systems project using ESP32 and Arduino C++.
