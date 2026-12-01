# ESP8266 publish MQ-7

Started from the template <https://github.com/HankB/ESP8266_RTOS_DS18B20_publish> and uses the MQ-7 driver developed in <https://github.com/HankB/ESP8266_MQ-7>. Inspiration for this approach is from [How to use a MQ-7 carbon monoxide detector module](https://www.youtube.com/watch?v=lX2YQBl-ggQ).

## MQ-7 Operation

This setup uses the operation as described in <https://github.com/HankB/ESP8266_MQ-7>. The sensor requires a 5V heater pulse for 60s followed by a 90s pulse at 1.4V. This is accomplished by:

1. Apply 5V to the board for 60s.
2. PWM modulate the 5V supply to approximate 1.4V
3. Repeat, capturing the measurement at the beginning of the next 5V segment.

## Purpose

Configure an ESP8266 to read DS18B20 sensor(s) and publish treadings via MQTT. Incorporate the MQ-7 driver from <https://github.com/HankB/ESP8266_MQ-7> and report those values as well.

## Status

* 2026-12-01 DS18B20 connected to D4 (`GPIO_NUM_2`), reading and reporting via MQTT.
* 2026-12-01 Added MX-7 driver and is now reporting to console.

```text
$ mosquitto_sub -v -t HA/esp8266.MQ-7/lab/DS18B20 -h mqtt
HA/esp8266.MQ-7/lab/DS18B20 {"heap":53676, "t":1796142889, "uptime":220, "temp":72.72, "device":"DS18B20"}
```

## TODO

* Fix hostname. Presently `espressif`.
* Identify and fix the message in the startup console:

```text
event_handler() base WIFI_EVENTsid, id 4
I (669) wifi: Huh?
```

## Build

[See notes on setup and build](./README-build.md)

## Errata

* Project structure is not standard due to my ignorance of Espressif's intended file structure. Instead of creating `.../components/<component>` I created the component file in the same directory as the `.../main/user_main.c` and headers in `.../main/include/`. I would gladly accept a PR to fix this.
* The original project employed a DS18B20 sensor just to have something to report. Since those are cheap and temperatue si somewhat useful, that portion is retained.
* I have prepended source and header file names with `my_` or `proj_` to avoid any confusion with Espressif's driver files.
