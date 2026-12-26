# Lusi Gallery · glitch transition

For the two-album ESP-IDF project. Back up main/main.c before extracting this update in the project root. Compare any local display or button changes with the new main/main.c. The archive leaves main/gallery.h, albums, configuration and photos untouched.

Run idf.py build and idf.py -p /dev/ttyACM0 flash from the activated ESP-IDF shell with your existing packed demo. No new Python packages or media assets are required. If photos changed, repack first using your usual workflow. The effect provides no encryption.

## Sequence

The main loop detects changes in gallery.hidden. It keeps the previously displayed View (pointer to the current crop and full source stride) and prepares the first destination View. The renderer generates each scanline directly in RGB565. A 340-byte scratch row feeds the existing DMA stripe. The animation uses elapsed milliseconds so slow transfers can skip frames without accumulating drift.

- fracture() shifts bands and narrow columns, separates RGB, and adds intersecting diagonal cuts and neon lines. Each entry and exit gets a fresh seed. A pattern lasts about 85 ms.
- static_row() uses only synthetic symbols and interference.
- text_row() reveals YOU HAVE ENTERED THE SECRET GALLERY one character at a time. The final crossfade uses a smoothstep curve.
- Hold GPIO00 and BOOT together for at least 800 ms to return. You can also abort the opening this way. Release both buttons to resume navigation.

## Adjusting the look

Edit main/glitch.h. The timing enum controls FX_BREAK, FX_NOISE, FX_CHAR, FX_HOLD, FX_FADE and FX_RETURN in milliseconds. Change neon[] for line colors. Change the divisor in f->ms/85 to a larger number for slower patterns. Adjust lines[], sizes[] and top[] together and update FX_CHARS to the sum of all five string lengths including spaces. Use only uppercase A through Z and spaces. Keep each line within 166 pixels including the shadow. The current font advance is six times the scale.

This effect includes rapid flicker. Avoid it if sensitive to flashing patterns. The preview is a host render, not a physical recording.
