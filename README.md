# Lusi Gallery · two albums for T-Display C5

ESP-IDF 5.5.5, 16 MiB ESP32-C5, ST7789 in 170 × 320 portrait. Images are embedded in the application. No network, SD card or phone required. Wi-Fi and Bluetooth are disabled. Use a power-only cable after flashing if you want to disconnect USB data.

## Test on a development board

The ZIP includes two teal primary charts and two coral hidden charts, already packed. Each album starts with a static 170 × 320 chart followed by a 340 × 320 horizontal pan. Wide images pause at each edge and reverse. A white border helps check panel alignment. Extract into a fresh folder. Back up your board first if you need the current contents. This partition table differs from Sentinel and flashing can overwrite stored data. Never flash this demo over a protected board.

    cd "$HOME/Projects/Lusi-Gallery"
    source "$HOME/esp/esp-idf-v5.5.5/export.sh"
    idf.py build
    bash check-radio.sh
    idf.py -p /dev/ttyACM0 flash

Release BOOT before reset. Leave any GPIO00 jumper disconnected. The first primary photo appears on startup. No serial console is expected.

- GPIO00 (GPIO0, A) goes back. BOOT (GPIO28, B) advances. Both wrap inside the current album.
- Tap A A B B A B A B while viewing the primary album. Release each key before the next and allow at most 1.5 seconds between presses. Navigation continues as you type. A mistake needs no reset, just enter the full code again.
- The eighth tap opens hidden photo 01. Hold both keys together for one second to return to primary photo 01. Reset or power cycling also clears hidden mode. No album selection is persisted.
- The code lives in main/gallery.h. It is an Easter egg, not encryption. A person with physical access can recover the demo images. The board does not enter automatic sleep.

## Changing pictures

Put primary files directly in photos/ and hidden files directly in photos/hidden/. Remove the four example PNGs before adding your own set. Each folder needs at least one JPEG, PNG, BMP or WebP. File names sort alphabetically, so use 01, 02, etc. Subdirectories are never scanned recursively. EXIF orientation is applied before scaling. Pictures already 320 pixels high keep their width. Narrow photos get black side bars. Other heights are scaled proportionally to 320.

Only repacking requires Pillow. From the project root run the following for non-sensitive test images.

    python3 -m venv ../gallery-tools
    ../gallery-tools/bin/python -m pip install 'Pillow>=9.1'
    ../gallery-tools/bin/python pack.py --demo

Then repeat the build, radio check and flash above. If you skip packing, the previous album stays embedded. Both albums share a 15 MiB pixel budget. Each 320-high image uses 640 × max(170, width) bytes. Compressed file sizes do not predict the final size. The packer prints the exact total and rejects oversized albums.

## Local tests

    cc -Wall -Wextra -Werror test.c -o /tmp/gallery-test && /tmp/gallery-test

Tests cover panning, debounce, 256 codes, timeout, wraparound and return to primary. They do not test physical hardware. If the panel is upside down, add ESP_ERROR_CHECK(esp_lcd_panel_mirror(screen,true,true)); after set_gap in main/main.c.

## Personal photos and protection
Use a dedicated unit only. This design deliberately has no updater.
Final protection can permanently prevent changing photos or restoring
the board. If you still need it for other projects, stay with the demo.

1. Work locally on encrypted storage. Put numbered JPG, PNG, BMP or WebP
   files inside photos/ and photos/hidden/. Convert HEIC first. The
   converter applies EXIF orientation, removes metadata and names, scales
   to 320 pixels high and preserves aspect ratio. Only the scaled RGB565 pixels go
   into flash. 15 MiB allows up to 144 exact-fit pictures or 43 at 16:9.
2. Run `../gallery-tools/bin/python pack.py --private`. This replaces
   the demo assets. Re-run after every change. The local binary, build
   tree and ELF contain recoverable pixels. Never distribute them.
3. For a production build, review the physical unit's eFuses, chip revision
   and ESP-IDF security instructions first. In idf.py menuconfig under
   Security features select hardware Secure Boot V2 with a securely stored
   signing key, flash encryption in Release mode with a unique device key,
   permanently disabled ROM download mode and no insecure/debug overrides.
   Keep JTAG disabled and virtual eFuses off. Use idf.py build and run
   bash check-radio.sh again. The compile guard checks configuration only.
   It cannot verify physical eFuses or protect the local build.
4. Production provisioning is intentionally manual. Follow Espressif's
   combined provisioning procedure for your installed version, including
   the signed bootloader. Prefer host-side pre-encryption to avoid writing
   plaintext pictures even temporarily. Verify the encrypted, signed
   firmware and key provisioning before irreversible lockout. Do not use
   the demo flash command for production. Neither packing nor building
   alone provisions the device.

Anyone holding the powered gallery can browse, photograph or record it.
Flash protection also cannot prevent capture of the LCD bus. The tap code only hides the second album from casual browsing.
Never use confidential content for initial testing.

* https://wiki.lilygo.cc/products/t-display-series/t-display-c5/
* https://docs.espressif.com/projects/esp-idf/en/stable/esp32c5/security/flash-encryption.html
* https://docs.espressif.com/projects/esp-idf/en/stable/esp32c5/security/secure-boot-v2.html
* https://docs.espressif.com/projects/esp-idf/en/stable/esp32c5/security/security-features-enablement-workflows.html
