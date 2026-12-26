"""Generate the ESP Web Tools manifest for ABYSS - Firmware."""
import json
import sys

version = sys.argv[1]
out_path = sys.argv[2]

manifest = {
    "name": "ABYSS - Firmware",
    "version": version,
    "new_install_prompt_erase": True,
    "improv": False,
    "builds": [
        {
            "chipFamily": "ESP32-S3",
            "parts": [
                {"path": "fw/bootloader.bin", "offset": 0},
                {"path": "fw/partitions.bin", "offset": 0x8000},
                {"path": "fw/boot_app0.bin", "offset": 0xE000},
                {"path": "fw/firmware.bin", "offset": 0x10000},
            ],
        }
    ],
}

with open(out_path, "w", encoding="utf-8") as f:
    json.dump(manifest, f, indent=2)

print("manifest written:", out_path, "version:", version)
