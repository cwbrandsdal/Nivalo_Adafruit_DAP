# Nivalo Adafruit DAP

Nivalo's maintained fork of Adafruit DAP for ESP32-to-STM32 SWD firmware
operations. It is based on upstream Adafruit DAP `1.8.3` at commit
`8ca356d92e73d0d1005534030849e7ca37324805` and retains the upstream BSD
license.

The deliberately small Nivalo delta adds STM32 device ID `0x421`, reports
transfer failures instead of passing them off as success, and pins the versions
of the libraries it needs.

Nivalo's ESP32 library,
[nivalo-esp32](https://github.com/cwbrandsdal/nivalo-esp32), carried these files
to program an STM32 beside the board. From version 2.1.0 it has no STM32 bridge,
and this repository is the fork's only home. The last version of the library
that uses it is tag
[`stm32-bridge`](https://github.com/cwbrandsdal/nivalo-esp32/tree/stm32-bridge),
with the host tests that run the STM32 driver against a fake debugger.

Every register and block transfer checks the debugger's status and transfer
count and returns false on a failure, with `error_message` saying what failed.
Block transfers need a word-aligned address; a read returns exactly the bytes
asked for (a final partial word is read whole), and a write takes whole words
only; the nRF flash writes pad their last word with `0xff`.
`computeFlashCRC32(addr, size, &crc)` sums what SWD reads and returns false on
a failed read; the two-argument form returns 0 (the SAM targets' own DSU sum
hides the checked one). A programmer can't be copied.

For the STM32, `select()`, `programPrepare()`, `programFlash()` and
`verifyFlash()` return every failure. `select()` refuses a blank or zero flash
size and keeps one only for a recognised device. Erasing (mass erase too) and
programming need this object's `select()` to be the latest successful one since
the shared SWD port was last connected, by any programmer object
(`dap_connect()`, which `targetConnect()` calls, another `select()` or
`deselect()` ends it), and stay inside the flash it found, with arguments
checked before the flash controller is unlocked. Addresses
below `0x08000000` are offsets into the flash, as `program_start()` returns
them. `programFlash()` pads an image's final partial word with `0xff`.
Flash-busy waits sleep a tick between polls and end after 40 s, and the unlock
keys go only to a locked controller, so a retry after a failed write can
program a known-good image. The sticky error clear (`dap_target_prepare()`,
`deselect()`) includes the write data error, which upstream's mask left set.
`deselect()` acts only for the programmer whose `select()` (failed or not) is
the latest since the last connect, and stops (and says so) as soon as a later
connect or `select()`, by any programmer including this one, say from inside its
error handler, supersedes it. It clears the error first and resets the
target only after a successful write catches the reset vector and a successful
status read clears any earlier reset indication, and switches halting debug off only once the reset
(`DHCSR.S_RESET_ST`) and the halt at the new image's reset vector are seen.
Otherwise the core isn't released and that's reported. With the STM32
target the error
handler passed to `begin()`
is only told about a failure and may return. The SAM and nRF targets still
carry on after calling it, so give them a handler that doesn't return.
`erase()`, `program_start()` and `programBlock()` keep upstream's signatures:
they stop at the first failure but can't return it.

CI compiles `examples/ci-compile`, a small STM32 programming consumer, for the
Feather ESP32 against this checkout (`pio run -d examples/ci-compile`).

## Upstream project description

Port of Free-DAP + edbg CMSIS-DAP controller software to Arduino.

This is a library that allows you to program various Cortex M chips that support programming via DAP from an arduino-compatible board. Tested with a Metro M0 / Arduino Zero as the 'host' and with ATSAMDxx M0 (SAMD21, SAMD09, SAMD10 etc), M4 ATSAMD51, nRF51, nRF52840, STM32F405 as the client but in theory any 3.3V Arduino board will work as host (just slower)

Works completely stand-alone, firmware is read from an SD card and uploaded directly from chip-to-chip. There are no computers required!

This is mostly a re-mix of Alex Taradovs excellent Free-DAP code @ https://github.com/ataradov/free-dap - we just put both halves into one library and wrapped it up in Arduino compatibility

Right now we only have commands for the ATSAMD, nRF, STM series. We'd be really into having other people add the SWD command magic for other chips, so if you do adapt this code for your favorite Cortex, please submit a pull request!

Other ARM chips should be (easily?) supportable. Copy Adafruit_DAP_SAM to a new file and make changes to support your favorite SWD-programmable chip.

Matching guide with some more information here https://learn.adafruit.com/programming-an-m0-using-an-arduino
