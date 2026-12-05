# Change request — MQTT-triggered OTA from the HA host

## Scope

Add an opt-in Waveshare firmware download path for operators outside the home
LAN. The Waveshare receives an authenticated MQTT trigger and fetches the ESPHome
OTA binary from a URL configured at build time. Native ESPHome OTA stays
available for bootstrap and rollback. The passive rollback configuration and
artifacts remain unchanged. The candidate includes the HA state resend fix.

## Download endpoint

The provisional candidate uses the configured MQTT broker hostname on HTTP
port 80 at `/balboa/firmware.ota.bin`. Confirm that this name reaches the HA
EC2 host from the Waveshare's home network and that the host can serve that exact
path. If HA or its proxy uses a different listener, hostname, port, or path, set
`waveshare_ota_url` accordingly before bootstrapping the device.

The endpoint must serve the OTA-format binary directly with a Content-Length.
HTTPS is supported with certificate verification enabled. Plain HTTP is also
supported. For either scheme, authenticate the expected binary digest from the
operator's local artifact. ESPHome checks that digest before completing the
update. HTTP does not provide transport confidentiality. Keep the download
endpoint restricted to the intended device or network because firmware can
contain deployment credentials. Redirects are disabled.

## Device and operator flow

1. Include [the opt-in package](../packages/waveshare_http_ota.yaml) in the
   control YAML. Set `waveshare_ota_url`, `waveshare_ota_header` (relative to
   the main YAML), and `waveshare_ota_key` (a unique, 32-byte random key
   encoded as lowercase hexadecimal and stored in local ESPHome secrets).
2. Install the bootstrap candidate through native OTA or USB after operator
   authorization. The installed v11 firmware cannot receive the new trigger.
3. Stage a later `firmware.ota.bin` at the configured EC2 path. Keep the exact
   same artifact locally for signing. Restrict MQTT write access to the
   maintenance command topic to the operator.
4. Subscribe to `balboa/waveshare/ota/challenge` and send the non-retained
   `CHALLENGE` request to `balboa/waveshare/ota/command`. The device issues
   a random nonce valid for 60 seconds and rate-limits challenge replies.
5. Run `python3 tools/sign-waveshare-ota.py <nonce> <path-to-firmware.ota.bin>`.
   Enter the key at the hidden prompt. Publish the resulting `FLASH` payload
   to `balboa/waveshare/ota/command` with retention disabled. The key stays
   local. The HMAC binds the current nonce and expected firmware digest.
   The device consumes the nonce before starting the OTA attempt.
6. Confirm the gateway returns online with the expected firmware version.
   ESPHome updates can interrupt gateway operation and reboot the device.
   Use the [commissioning and rollback procedure](bp200g1-commissioning.md)
   if the gateway fails to recover. Rollback to v11 removes the MQTT OTA handler.

## Acceptance

- Offline: verify baseline hashes, run the existing host suites, and compile
  the bootstrap candidate outside the protected build directory.
- During an authorized maintenance window: verify the URL from the home
  network, bootstrap via native OTA or USB, and verify that an altered HMAC,
  expired/consumed nonce, and mismatched firmware digest each fail.
- Verify an authorized update end to end and check availability, firmware
  version, and spa operation after reboot. Keep EC2/MQTT/HA changes and all
  device actions subject to operator authorization.
