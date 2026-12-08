"""Adapt the official ESP8266 AT 2.2.2.0 factory image to GPIO1/GPIO3."""

import argparse
import hashlib
from pathlib import Path


OFFICIAL_SHA256 = "c13af3091b1e7fe97539f05e66ee318bd696ec0b1810e297f82de356de1e0ae2"
PREPARED_SHA256 = "eaa66aa765fd9d8dde39c443567910082c9aebbc1a4b5e1b9cfcd4174a42fa63"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("factory_image", type=Path, help="Official factory_WROOM-02.bin")
    parser.add_argument(
        "--output", type=Path,
        default=Path(__file__).resolve().parents[1] / "Project1/ESP8266_AT/factory_WROOM-02_V2.2.2.0_USB_UART.bin",
    )
    args = parser.parse_args()
    if args.output.exists():
        parser.error("Output already exists; choose a new --output path.")
    firmware = bytearray(args.factory_image.read_bytes())
    if hashlib.sha256(firmware).hexdigest() != OFFICIAL_SHA256:
        parser.error("Input is not the verified official WROOM-02 AT 2.2.2.0 factory image.")
    # Factory UART parameters: TX, RX, CTS, RTS, TX control. 0xFF disables a pin.
    firmware[0xF1010:0xF1015] = bytes([1, 3, 255, 255, 255])
    digest = hashlib.sha256(firmware).hexdigest()
    if digest != PREPARED_SHA256:
        parser.error("Prepared image checksum mismatch.")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open("xb") as output:
        output.write(firmware)
    print(f"Created: {args.output}")
    print(f"SHA-256: {digest}")


if __name__ == "__main__":
    main()
