# MicroBlaze SoC: Classic Snake Game

## Overview
This project is a Hardware/Software co-design implementation of the classic Snake video game, built on a Basys 3 (Artix-7) FPGA. The system is driven by a Xilinx MicroBlaze soft-core processor that communicates with multiple custom-designed hardware peripherals via the AXI4-Lite bus interface. It serves as a comprehensive demonstration of bridging custom RTL hardware with bare-metal C application logic.

## Game Mechanics & Peripheral Integration
The game logic is executed in software (C), while the physical interaction and rendering are offloaded to specific hardware IP blocks. The system successfully synchronizes 5 distinct peripheral interfaces:

* **VGA Controller:** Renders the active game state in real-time, including the grid, the snake's body, and the food.
* **Matrix Keypad:** Handles user input, providing zero-latency directional control (Up, Down, Left, Right) to navigate the snake.
* **LCD Display:** Serves as the scoreboard, dynamically updating the player's points as food is consumed.
* **Audio Subsystem:** Generates sound effects triggered by specific software events, such as eating food or triggering a game-over collision.
* **LED Indicators:** Provide supplementary visual feedback regarding the current state of the system and the game.

## System Architecture
The project repository is strictly divided into two domains:

* **Hardware (hw/):** Contains the physical architecture developed in Xilinx Vivado. This includes the MicroBlaze processor configuration, the custom IP repository for the peripherals, the Block Design generation script, and the physical constraints.
* **Software (sw/):** Contains the bare-metal C source code developed in Xilinx Vitis. It manages the core game loop, collision detection algorithms, state machines, and low-level memory-mapped register access to control the AXI peripherals.

## How to Rebuild the Project
### 1. Hardware Generation (Vivado)
1. Create a new RTL project for the Artix-7 `xc7a35tcpg236-1` FPGA.
2. Add the `/hw/ip_repo` directory to the Vivado IP Repositories settings to load the custom peripherals.
3. Open the Tcl Console and source the block design script to rebuild the hardware:
   `source ./hw/bd/recrear_sistema.tcl`
4. Generate the HDL Wrapper, add the constraints from `/hw/xdc`, and generate the Bitstream.
5. Export the Hardware platform (XSA file).

### 2. Software Compilation (Vitis)
1. Create a new bare-metal Application Project using the exported XSA platform.
2. Import the C source files from the `/sw/src/` directory.
3. Compile the application to generate the ELF executable and launch it on the hardware.

---
*Developed as the final project for the Embedded Systems course.*