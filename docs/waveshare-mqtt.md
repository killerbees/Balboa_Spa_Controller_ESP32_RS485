# Waveshare MQTT topic reference

The BP200G1 gateway is named `waveshare-balboa` and uses the MQTT prefix
`balboa/waveshare`. In the tables below, paths starting with `/` are relative
to that prefix. Other paths are complete MQTT topics.

This reference describes the preserved local passive configuration and the v11
control candidate (`2026.11.15.25`) recorded in [project state](../PROJECT_STATE.md).
The round-robin behavior below describes the updated source. The saved v11 image
used the earlier callback-based refresh. This reference is based on configuration
and source inspection. Broker subscriptions, delivery,
and the firmware currently running on the device were not verified live.

## Publishes

| Topic | Payload and trigger | Profile |
| --- | --- | --- |
| `/status` | Plain `online` on connect, `offline` on clean shutdown or via the broker's last will after an unclean disconnect. Retained, QoS 0. | Passive |
| `/availability` | Same plain availability payloads. The saved v11 YAML sets retain for birth, shutdown and last will, all QoS 0. | v11 |
| `/status` | Non-retained QoS 0 JSON with `schema_version: 2` and `message` of `CONFIG`, `STATUS`, `DEBUG`, or `COMMAND`. CONFIG describes decoded equipment. The other messages come from root commands. | v11 |
| `/diagnostics/state` | Non-retained QoS 0 JSON every 30 seconds. Fields are `uptime_s`, `mode: "passive"`, and, when available, `wifi_rssi_dbm` and `wifi_channel`. | Passive |
| `/diagnostics/rs485` | Non-retained QoS 0 JSON every 30 seconds. [Schema v1 source](../packages/rs485_diagnostics.yaml) defines receive, registration, READY and transmit counters, including hexadecimal channel keys in `ready_by_channel` and nullable last-TX fields. | Passive |
| `/debug` | ESPHome log text using the default retained QoS 0 log configuration. v11 disables MQTT log forwarding. | Passive |
| `homeassistant/<component>/waveshare-balboa/<object_id>/config` | Retained Home Assistant discovery JSON describing entities, available controls and their topic paths. | Both |
| `esphome/discover/waveshare-balboa` | Retained QoS 2 ESPHome device metadata JSON, including device name, network addresses when available, MAC address, board and ESPHome version. Published on connect and in response to the discovery requests below. | Both |

MQTT availability tracks the broker connection. RS-485 liveness is reported by
`/binary_sensor/spa_bus_connected/state`. The separate, optional
`/diagnostics/rs485/events/v1` stream requires the
[RS-485 events package](../packages/rs485_events.yaml). That package attempts a
bounded, non-retained QoS 1 batch every five seconds. v11 makes its bounded event
buffer available through `DEBUG 8`.

## Home Assistant entity topics

These are plain-text payloads. Entity states use QoS 0. The passive ESPHome
configuration uses the default retained entity states. The v11 MQTT overlay
uses non-retained entity states. A state may only become available after the
gateway receives the corresponding spa observation. With schema v2 enabled, the updated
firmware keeps entity updates on change and resends one spa entity per second in
round-robin order, including unchanged switches. Spa state resends pause when
the RS-485 link is down. The bus-connected entity can still report link loss.

| Publishes | Subscribes | Payload |
| --- | --- | --- |
| `/switch/spa_jets/state` | `/switch/spa_jets/command` | `ON`, `OFF`. ON requests pump 1 low speed. |
| `/switch/spa_light/state` | `/switch/spa_light/command` | `ON`, `OFF` for light 1. |
| `/switch/spa_hold/state` | `/switch/spa_hold/command` | `ON`, `OFF` for hold mode. |
| `/select/spa_heating_mode/state` | `/select/spa_heating_mode/command` | `ready`, `rest`. The select reports Ready-in-Rest as `ready`. |
| `/select/spa_temperature_range/state` | `/select/spa_temperature_range/command` | `high`, `low`. |
| `/select/spa_temperature_scale/state` | `/select/spa_temperature_scale/command` | `celsius`, `fahrenheit` for the spa display scale. |
| `/number/spa_filter_1_start_hour/state` | `/number/spa_filter_1_start_hour/command` | Whole hour, 0–23. |
| `/number/spa_filter_1_duration/state` | `/number/spa_filter_1_duration/command` | Whole minutes. The entity declares 0–1439. |
| `/climate/spa/target_temperature/state` | `/climate/spa/target_temperature/command` | Decimal temperature in °C. |
| `/climate/spa/mode/state` | `/climate/spa/mode/command` | Reports `heat`. ESPHome accepts `off` and `heat` as climate modes, but the Balboa climate adapter ignores mode changes. Use the heating mode select for Ready/Rest. |
| `/climate/spa/current_temperature/state` | — | Decimal temperature in °C. |
| `/climate/spa/action/state` | — | `heating` or `idle`. |
| `/sensor/spa_current_temperature/state`, `/sensor/spa_target_temperature/state` | — | Decimal temperatures in °C. |
| `/binary_sensor/spa_heating/state`, `/binary_sensor/spa_priming/state`, `/binary_sensor/spa_filter_cycle_1_running/state`, `/binary_sensor/spa_bus_connected/state` | — | `ON`, `OFF`. |
| `/binary_sensor/spa_circulation_pump/state` | — | `ON`, `OFF`. With the [circulation pump package](../packages/spa_circulation_pump.yaml), reports the pack’s decoded circulation flag. |
| `/sensor/spa_model/state`, `/sensor/spa_firmware_version/state`, `/sensor/spa_notification/state` | — | Model name, spa firmware version, or notification text. |
| `/sensor/waveshare_wifi_rssi/state`, `/sensor/waveshare_wifi_channel/state` | — | RSSI in dBm and Wi-Fi channel number, configured to sample every 10 seconds. Exposed as entities in v11. Passive reports them in `/diagnostics/state`. |
| — | `/button/spa_clear_notification/command`, `/button/spa_normal_operation/command` | `PRESS` for the named spa action. |
| — | `/button/waveshare_restart/command` | `PRESS` restarts the gateway, including in passive mode. |

The Home Assistant command subscriptions use QoS 0. Publish commands without
retention. Passive mode still exposes these MQTT subscriptions and prevents
spa-bound writes through the read-only protocol engine. In active mode the
engine applies its registration and command guards. Entity state reflects
observations and is separate from command delivery or physical execution.

## Other subscriptions

| Subscribes | QoS | Payload and behavior |
| --- | --- | --- |
| `/command` | 1 | Schema v2 only. `STATUS 0\|1\|2\|3\|5\|8` requests diagnostic sections. `DEBUG 0\|8` requests runtime details or a bounded event batch. `LIGHT [index] ON\|OFF` requests a light state in active operation, with index 1 implied or index 2 explicitly selectable by the parser. Replies are JSON on `/status`. See the [schema v2 payload reference](mqtt-command-state-schema.md). |
| `esphome/discover` | 2 | Any payload triggers the ESPHome device metadata response. |
| `esphome/ping/waveshare-balboa` | 2 | Any payload triggers the same ESPHome device metadata response. |

The root subscription is enabled by `mqtt_command_state: true`. The preserved
passive configuration leaves that option at its default of false. A build that
enables it while remaining read-only can answer STATUS and DEBUG requests.
