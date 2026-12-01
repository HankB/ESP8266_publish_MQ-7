# Setup, Build and Configuration

## Setup

## Configuration

* `make menuconfig` -> Component config -> Newlib and uncheck "Enable 'nano' formatting options for printf/scanf family" to enable floating point output. Sav and exit.
* Options such as WiFi credentials and One-Wire configuration are directly set in local headers.
* User must provide `.../main/include/secrets.h` which contains:

```text
static const char* __attribute__((unused)) mqtt_server = "mqtt://my_mqtt_broker.localdomain";
static const char* __attribute__((unused)) ssid = "my_ssid";
static const char* __attribute__((unused)) password = "my_wifi_password";
```

## Build

