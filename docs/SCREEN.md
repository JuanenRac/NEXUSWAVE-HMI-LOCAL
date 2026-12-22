# The screen

Firmware for the Guition JC1060P470C (ESP32-P4 with ESP32-C6, 7-inch 1024 x 600 touch screen), the board that runs the solar screen of A.R.M.O.R. of the same author. The board, display, touch, cable and Wi-Fi code comes from that screen. **This firmware has not been run on a board.**

## What it does

* **Status page:** reads `GET /api/v1/chain` and `GET /api/v1/info` of NEXUSWAVE-SERVER over HTTP (with the read token when one is set) and shows one card per node: level, clock drift, packets received and lost, RDS and peak limiter. A node that lost packets since the reading before is shown as degraded; a reading that gets old shows as no data. Simulated values are marked as such.
* **It only reads.** It sends no message and no command to the server or to a node, so it cannot switch an emission on.
* **Settings:** language (English, Spanish, German, French, Italian, Japanese, Chinese, Portuguese), theme (five; the main one is white, silver and blue) and brightness, Wi-Fi with a search of the networks, a fixed address for the cable or Wi-Fi, server, port, token and reading interval. A change of the network restarts the screen.

## Updates

Both ways are **off** until they are switched on on the Updates page. Only an image with a valid `.sig.json` is installed: Ed25519 over the component (which names the board), the version and the SHA-256, with the public key in `core/update_trust.hpp`. The image must be this program, for this board and newer than the one that runs. Installing needs two touches. A new image is kept after one minute of running; if it restarts before that, the previous one comes back.

* **From GitHub:** "Check now" asks for the latest release of this repository and downloads `nexuswave-hmi-local-X.Y.Z-<board>.bin` and its `.sig.json`.
* **From a package sent to the screen:** "Receive a package" opens a web page on the screen for five minutes, protected by a six-digit code shown on the glass. Send the `.bin` and its `.sig.json` there, then confirm on the screen. The page is plain HTTP: the code only limits who may try, the signature decides.

Signing, on the computer that holds the private key:

```
node tools/sign_firmware.mjs --key /path/outside/the/repository.pem nexuswave-hmi-local-X.Y.Z-jc1060-rev3-newpanel.bin
```

## Writing it by cable

The workflow "Firmware check (ESP32-P4)" keeps, for each chip revision, the application image and a complete image (`-complete.bin`, written at address 0). Read the revision with `python -m esptool --chip esp32p4 -p COMx chip-id`. Keep a copy of the whole flash first if the board holds another firmware that must come back:

```
python -m esptool --chip esp32p4 -p COMx -b 460800 read-flash 0x0 0x1000000 backup-16MB.bin
python -m esptool --chip esp32p4 -p COMx -b 460800 write-flash 0x0 nexuswave-hmi-local-X.Y.Z-jc1060-rev3-newpanel-complete.bin
```

Writing the copy back at address 0 returns the board to what it was.

## Not there yet

* Nothing has been tried on the board: screen, touch, cable, Wi-Fi, the server link and both ways of updating.
* The settings, with the Wi-Fi password and the read token, are kept unencrypted in the flash, and there is no PIN: whoever touches the screen can change them. An update still needs a valid signature.
* The server is read over plain HTTP.
* The firmware of the ESP32-C6 is not updated by this program; it uses the one already on the board.
* No image is published in a release yet.
