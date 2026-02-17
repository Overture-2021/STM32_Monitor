# CG2028 Assignment: `main.c` Behavior

This project runs on the B-L4S5I-IOT01A board and combines:
- Wi-Fi messaging (via ISM43362)
- Fall detection from accelerometer + gyroscope
- OLED status display
- UART telemetry output

## Startup Sequence

At boot, `Core/Src/main.c` performs the following in order:

1. `HAL_Init()`
2. `MX_I2C1_Init()`
3. OLED init and clear (`SeeedOLED_Init`, `SeeedOLED_ClearDisplay`)
4. `wifi_test_run()`
5. `TCPSendString("Hello Alone")`
6. `HAL_Delay(10000)` (10 seconds)
7. `UART1_Init()`
8. BSP init for LED, pushbutton, accelerometer, gyroscope

`wifi_test_run()` (in `Core/Src/wifi_test.c`) brings up Wi-Fi and sends `"Hello!"` once.

## Main Loop Behavior

After initialization, the loop runs every ~100 ms:

1. Toggles `LED2`.
2. Reads accelerometer XYZ and stores values in 4-sample circular buffers.
3. Reads gyroscope XYZ and scales to deg/s.
4. Computes:
- Moving-average acceleration (`mov_avg_C`, window size 4)
- Acceleration magnitude
- Gyroscope magnitude
5. Applies fall/jolt logic.
6. Updates OLED text.
7. Reads pushbutton to clear fall state.
8. Sends diagnostic lines over UART (after first few samples).

## Fall Detection Logic

The code marks a potential fall (`jolt = 1`) when:
- Acceleration magnitude `< 8.0`
- Gyroscope magnitude `> 100.0`

Then:

1. It first shows a confirmation prompt on OLED (`"Did you fall?"`).
2. If the state persists long enough (`time_lying > 50`), it:
- Displays `"Fall Detected"`
- Calls `TCPSendString("FALL!!!!!")`
- Latches the fall state (`fall = 1`, `time_lying = 100`)

Pushbutton press clears `fall`, `jolt`, and `time_lying`.

## TCP Message Events

Messages currently sent to the configured server are:

1. `"Hello!"` during `wifi_test_run()`
2. `"Hello Alone"` immediately after `wifi_test_run()` in `main`
3. `"FALL!!!!!"` when fall condition is confirmed

`TCPSendString(...)` opens a TCP client connection, sends one string, then closes the connection.

## Configure Connection To Your Server

Before running, update Wi-Fi and server settings in `Core/Src/wifi_test.c`:

1. Set your Wi-Fi credentials:
- `WIFI_SSID`
- `WIFI_PASS`

2. Set your server endpoint:
- `WIFI_SERVER_IP_0`
- `WIFI_SERVER_IP_1`
- `WIFI_SERVER_IP_2`
- `WIFI_SERVER_IP_3`
- `WIFI_SERVER_PORT`

3. Ensure the MCU and server are on the same reachable network/subnet.
4. Start your server listener (for example `python server.py`) and note the printed server IP.
5. Rebuild and flash firmware after changing these values.
