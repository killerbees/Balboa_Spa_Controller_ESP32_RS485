#!/usr/bin/env python3
"""Print an authenticated OTA command without connecting to MQTT."""

import argparse
import getpass
import hashlib
import hmac
import re
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("nonce", help="fresh value from balboa/waveshare/ota/challenge")
    parser.add_argument("firmware", type=Path, help="local firmware.ota.bin")
    args = parser.parse_args()
    if re.fullmatch(r"[0-9a-f]{32}", args.nonce) is None:
        parser.error("nonce must be 32 lowercase hexadecimal characters")

    key = getpass.getpass("Waveshare OTA signing key: ")
    if re.fullmatch(r"[0-9a-f]{64}", key) is None:
        parser.error("the signing key must be 64 lowercase hexadecimal characters")

    with args.firmware.open("rb") as firmware:
        digest = hashlib.file_digest(firmware, "md5").hexdigest()
    request = f"{args.nonce} {digest}"
    mac = hmac.digest(key.encode(), f"balboa/waveshare/ota/v1 {request}".encode(), "sha256")
    print(f"FLASH {request} {mac.hex()}")


if __name__ == "__main__":
    main()
