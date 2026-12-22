# TASK: Complete STM32F103C8T6 Firmware OTA Update Through ESP32

## 1. Project Context

I already have an existing ESP32 project with the following components:

- A Web Dashboard that is already implemented.
- A firmware management interface.
- A database/storage management system for firmware `.bin` files.
- SPIFFS on ESP32 is used to store uploaded STM32 firmware `.bin` files.
- STM32F103C8T6 Bootloader source code is already available.
- STM32F103C8T6 Application source code is already available.
- ESP32 and STM32 communicate through UART.

Your task is to inspect the existing project and complete the remaining STM32 firmware OTA update functionality.

**IMPORTANT: Do not rebuild the existing Web Dashboard, database, or SPIFFS firmware storage system. Reuse the existing implementation.**

## 2. Main Objective

Implement a complete firmware update workflow:

Web Dashboard → ESP32 → SPIFFS → UART → STM32 Bootloader → STM32 Flash → Application.

The ESP32 acts as the firmware update controller. It must read the selected `.bin` file from SPIFFS and transmit it to STM32 through UART.

The STM32 Bootloader receives the firmware, validates it, writes it into the Application Flash region, and transfers execution to the new Application.

## 3. Phase 1: Inspect the Existing Project

Before modifying any code:

1. Analyze the entire project structure.
2. Identify:
   - ESP32 main application files.
   - Web Dashboard and API endpoints.
   - Firmware upload and management functions.
   - SPIFFS initialization and file access.
   - Existing firmware `.bin` storage paths.
   - UART configuration and communication code.
   - STM32 Bootloader source code.
   - STM32 Application source code.
   - Existing firmware metadata and version management.
3. Identify which components are already implemented and which are missing.
4. Check whether the existing UART protocol is compatible between ESP32 and STM32.
5. Check the STM32 linker script and Flash memory layout.

Do not assume filenames, directory structures, UART pins, or protocol definitions. Inspect the actual source code.

Provide a short implementation plan before making changes.

## 4. Phase 2: ESP32 Firmware Update Controller

Implement the firmware update controller on ESP32.

Requirements:

1. Allow the Web Dashboard to select an existing firmware `.bin` stored in SPIFFS.
2. Open and read the selected firmware file from SPIFFS.
3. Verify that the file exists and is readable.
4. Calculate the firmware size.
5. Calculate CRC32 of the firmware.
6. Check the firmware size against the available STM32 Application Flash capacity.
7. Establish UART communication with STM32.
8. Request STM32 Bootloader update mode.
9. Perform a handshake before transferring firmware.
10. Transmit firmware in packets.
11. Wait for ACK/NACK from STM32.
12. Implement packet timeout and retry mechanisms.
13. Track the number of transmitted bytes.
14. Calculate update progress as a percentage.
15. Handle communication failures and unexpected responses.
16. Send an update-complete notification to the Web Dashboard.

Important:

- Do not load the entire firmware file into RAM.
- Read the firmware from SPIFFS in small chunks.
- Use a configurable packet size.
- Avoid blocking the ESP32 Web Server during firmware updates.
- Use FreeRTOS tasks or another appropriate asynchronous mechanism.
- Ensure that only one update operation can run at a time.

## 5. Phase 3: UART Communication Protocol

Inspect the existing STM32 Bootloader protocol first.

If a protocol already exists, reuse it and complete missing functionality.

If the protocol is incomplete, implement a reliable packet-based protocol containing:

- Packet synchronization.
- Command type.
- Packet sequence number.
- Data length.
- Firmware data.
- Packet CRC/checksum.
- ACK/NACK response.

Required commands may include:

- HELLO
- GET_BOOTLOADER_INFO
- START_UPDATE
- ERASE_APPLICATION
- WRITE_DATA
- VERIFY_FIRMWARE
- EXECUTE_APPLICATION
- ABORT_UPDATE

Define exact packet formats and response formats consistently on both ESP32 and STM32.

Do not independently implement different protocol formats on the two devices.

## 6. Phase 4: STM32 Bootloader

Inspect the existing Bootloader code and complete the missing functions.

Requirements:

1. Initialize system clock and UART.
2. Receive and validate update requests.
3. Validate firmware header and metadata.
4. Check firmware size against Application Flash boundaries.
5. Erase only the Application Flash region.
6. Receive firmware packets.
7. Validate packet sequence and checksum.
8. Program Flash using the STM32F1 HAL Flash API.
9. Handle Flash programming errors.
10. Verify written data.
11. Calculate CRC32 of the complete Application firmware.
12. Compare calculated CRC32 with the expected CRC32.
13. Mark firmware valid only after successful verification.
14. Jump to the new Application.

Do not erase or overwrite the Bootloader Flash region.

Do not jump to Application if firmware validation fails.

Ensure the Bootloader remains recoverable if the update is interrupted.

## 7. Phase 5: STM32 Application

Inspect the existing Application project.

Verify:

- Application Flash start address matches the Bootloader memory layout.
- Linker script FLASH origin and length are correct.
- Vector Table Offset (VTOR) is configured correctly.
- Interrupt vector addresses are correct.
- Application startup works when launched by the Bootloader.
- Application can operate normally after a firmware update.

Do not rewrite existing application functionality unless required for OTA compatibility.

## 8. Phase 6: Web Dashboard Integration

Reuse the existing Web Dashboard.

Add or complete the firmware update controls:

- Firmware file selection.
- Firmware version and file size.
- Start update button.
- Cancel update button, if safely supported.
- Current update status.
- Progress percentage.
- Transmitted bytes / total bytes.
- Current update stage.
- Success and failure messages.

Suggested update stages:

1. Preparing firmware.
2. Initializing UART.
3. Entering STM32 Bootloader.
4. Erasing Application Flash.
5. Transmitting firmware.
6. Verifying firmware.
7. Rebooting STM32.
8. Update completed.

The Dashboard must receive real progress updates from ESP32, not simulated progress.

## 9. Phase 7: Safety and Reliability

Implement the following protections:

- Validate firmware file size.
- Validate firmware header.
- Validate firmware CRC32.
- Prevent writing outside the Application Flash region.
- Prevent concurrent update operations.
- Implement ACK/NACK and timeout handling.
- Implement packet retry with a limited retry count.
- Handle ESP32 restart and interrupted UART communication.
- Do not report update success before STM32 confirms successful verification.
- Keep Bootloader protected from Application updates.

Important hardware limitation:

STM32F103C8T6 has nominally 64 KB Flash and 20 KB SRAM. Verify the actual Flash capacity of the physical MCU and do not assume that a larger memory size is available.

Also consider power loss during Application erase/programming. The Bootloader must remain operational so that firmware can be retransmitted.

## 10. Phase 8: Testing

After implementation, provide a testing procedure covering:

1. Normal firmware update.
2. Invalid firmware file.
3. Incorrect CRC32.
4. Firmware exceeding Application Flash capacity.
5. UART disconnection during transmission.
6. Packet timeout.
7. Packet retransmission.
8. ESP32 restart during update.
9. STM32 restart during update.
10. Successful Application startup after update.

Provide UART debug logs for both ESP32 and STM32.

## 11. Development Rules

- First inspect the existing source code.
- Reuse existing functions and architecture whenever possible.
- Do not duplicate existing firmware upload or SPIFFS storage functionality.
- Do not delete or modify unrelated features.
- Do not replace the existing Web Dashboard.
- Keep code modular and maintainable.
- Use the existing coding style and framework.
- Ensure ESP32 and STM32 use exactly the same UART protocol.
- Avoid unnecessary dynamic memory allocation.
- Do not claim functionality is implemented unless it is actually implemented and verified.
- Build the ESP32 and STM32 projects after modifications, if the development environment supports it.
- Fix compilation errors introduced by your changes.
- Document all modified files and hardware connections.

## 12. Expected Deliverables

At the end, provide:

1. Updated ESP32 source code.
2. Updated STM32 Bootloader source code.
3. Updated STM32 Application source code, if modifications are required.
4. UART protocol documentation.
5. Flash memory layout documentation.
6. Web Dashboard integration details.
7. A list of modified and newly created files.
8. Build results for ESP32 and STM32.
9. A step-by-step firmware OTA testing guide.

Start by inspecting the existing project. Do not immediately rewrite the code. Identify the current implementation, missing components, and compatibility issues before making changes

# Final
