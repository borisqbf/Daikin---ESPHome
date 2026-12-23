# Daikin200 and Daikin280 for ESPHome

Control a Daikin air conditioner from Home Assistant and keep using the original handheld remote. These external ESPHome climate components transmit IR commands and decode compatible commands received from the remote. With the ESPHome native API enabled, no MQTT broker is required.

The climate entity shows the last command sent or received. It cannot confirm the indoor unit acted on that command. If the remote reaches the air conditioner but misses the receiver, their states can differ.

## Choose a protocol

| ESPHome platform | Reference remote | Setpoint | Swing |
| --- | --- | --- | --- |
| `daikin200` | BRC4M150W16 | 16–30 °C in 1 °C steps | Vertical |
| `daikin280` | ARC466A26 | 16–32 °C in 0.5 °C steps | Vertical, horizontal or both |

These are the capabilities declared in the component headers. Individual units may support a smaller range. Both transmit on a 38 kHz carrier. Daikin280 also exposes Boost and Eco presets.

## Start with the D1 mini example

[example.yaml](example.yaml) configures an ESP8266 D1 mini for Daikin200. The IR transmitter uses GPIO4 (D2) with 50% carrier duty. The receiver uses GPIO5 (D1), inverted input, a 40 ms idle timeout, a 50 µs filter and a 4 kB buffer. The climate component references the transmitter as `tx1` and the receiver as `rx1`.

1. Copy the example into your ESPHome configuration directory. Change the node name if you already have an `ac-example` device.
2. Define `api_encryption_key`, `wifi_ssid`, `wifi_password`, `ap_password` and `ota_password` in your local `secrets.yaml`. Use a separate password for OTA updates. Keep that file private.
3. The example fetches the component from GitHub. No local copy of the components directory is needed.

```yaml
external_components:
  - source: github://borisqbf/Daikin---ESPHome@main
    components: [daikin200]
```

4. For Daikin280, change both `components: [daikin200]` and `platform: daikin200` to use `daikin280`. The transmitter and receiver IDs stay the same.
5. Check the pin assignments against your hardware. Validate and compile the configuration before installing it. Once you have a working build, consider pinning the source to a tested release tag.

## If transmission works but the remote is ignored

Check the receiver's `idle` setting first. The decoder needs the entire message in one capture. Daikin200 has a 29.4 ms gap within a message. Daikin280 has gaps of up to 35.5 ms. The ESPHome default of 10 ms can split a valid message into fragments.

The D1 mini example uses `idle: 40ms` to keep the sections together. Some ESP32 variants have a lower limit at the default RMT clock resolution. Check the [receiver documentation](https://esphome.io/components/remote_receiver/) for your board before compiling.

## Check operation

1. Validate the YAML and compile for your board.
2. Send a temperature change from Home Assistant and confirm the indoor unit responds.
3. Change the temperature with the handheld remote in sight of the receiver. Check that the climate entity follows.
4. Test power, operating modes, fan and swing separately.

If reporting a problem, include the indoor unit and remote models, ESPHome version, board, protocol and whether transmission or reception failed. Remove credentials from logs and YAML.

## Background

The project grew out of work on Daikin support in [IRremoteESP8266](https://github.com/crankyoldgit/IRremoteESP8266) and [Tasmota](https://github.com/arendst/Tasmota). For the Daikin200 protocol, see IRremoteESP8266 issues [1802](https://github.com/crankyoldgit/IRremoteESP8266/issues/1802) and [2299](https://github.com/crankyoldgit/IRremoteESP8266/issues/2299).
