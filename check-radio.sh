#!/usr/bin/env bash
set -eu
symbols=$(riscv32-esp-elf-nm --defined-only build/lusi_gallery.elf)
if grep -E ' (esp_wifi_init|esp_wifi_start|esp_bt_controller_init|nimble_port_init|esp_ieee802154_enable|esp_phy_enable)$' <<<"$symbols"; then
    echo "Unexpected radio symbols. Inspect the link map before flashing."
    exit 1
fi
echo "No known radio startup entry points in application ELF. This is a static check only."
