# BTHome water meter

ESP32 firmware that counts flow sensor pulses with the ULP coprocessor during deep sleep
and periodically broadcasts the total water volume as BTHome BLE advertisements.
Home Assistant discovers the device automatically through any BLE gateway in range
(e.g. a Shelly with bluetooth proxy enabled).

Built for a YF-B2 hall flow sensor (660 pulses per litre) on a DFRobot FireBeetle 2
ESP32-E. Forked from [lipov3cz3k/bthome-watermeter](https://github.com/lipov3cz3k/bthome-watermeter).

## How it works

1. The ULP FSM samples the sensor GPIO every 1 ms in deep sleep, counts signal edges,
   and keeps time by counting its own wakeups.
2. The main CPU wakes, adds the counted edges to a running total in RTC memory,
   broadcasts the volume and goes back to sleep. It wakes on any of:
   - a periodic report while flow continues (`FLOW_PERIOD_MS`),
   - an immediate report on flow start
   - a final report a few seconds after flow stops (`FLOW_STOP_MS`),
   - a 15 minute heartbeat that also carries battery voltage and keeps the device
     available in Home Assistant,
   - an overflow guard before the 16 bit edge counter could wrap during sustained flow,
   - optionally after every n millilitres (`REPORT_VOLUME_ML`).

The total survives deep sleep but not power loss or reflashing. That is fine:
the advertised value is a monotonic counter, and a Home Assistant utility meter
helper treats a decrease as a meter reset and keeps accumulating.

## Configuration

All parameters live in [src/config.h](src/config.h): pulse GPIO, pulses per litre,
heartbeat interval, flow report timers, volume triggered reporting, battery
monitoring, ULP sampling period and debounce.

## Usage

1. Build and upload with PlatformIO (`pio run -t upload`).
2. Connect the sensor: red to 3V3, black to GND, yellow (open collector output) to the
   pulse GPIO (`PULSE_GPIO` in `src/config.h`). The internal pull-up is enabled, no external resistor needed.
3. The device appears in Home Assistant as a BTHome water sensor. Add a utility meter
   helper on top of it for resettable consumption tracking and alerts.

## References

1. [BTHome](https://bthome.io/)
2. [BTHome Weather Station](https://github.com/stumpylog/bthome-weather-station)
3. [ULP Pulse Counting Example](https://github.com/espressif/esp-idf/tree/v4.3.4/examples/system/ulp)
