# Firmware Starter

The current build and configuration instructions are maintained in [`firmware/README.md`](../firmware/README.md). It describes the ESP-IDF version, GPIO/UART mapping, network security behavior, API semantics, host tests, and features that are not implemented.

Firmware is not proof of hardware behavior. The board has no direct light-load output, and a webhook delivery result does not confirm the external light changed state. Follow the [SELV board bring-up plan](selv-board-bring-up-plan.md) before connecting the sensor or external services to a fabricated board.
