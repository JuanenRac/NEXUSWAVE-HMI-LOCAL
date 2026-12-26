# The screen

Firmware for the Guition JC1060P470C (ESP32-P4 with ESP32-C6, 7-inch 1024 x 600 touch screen), the board that runs the solar screen of A.R.M.O.R. of the same author. The board, display, touch, cable and Wi-Fi code comes from that screen. **This firmware has not been run on a board.**

## What it does

A start screen shows the logo of the brand in motion and, under it, a bar that follows what is being started; it stays at least 3 s. The drawing is `main/splash/logo.svg`; `tools/make_splash.py` cuts it into the layers of `main/splash/`, which the firmware keeps as PNG and unpacks while the screen is shown. Then: a bar on top with the link with the server (a USB or Wi-Fi sign with the colour of its state; a touch opens the server page), the chain, the alarms and the signed in account, a short menu with icons on the left and one page at a time.

The side column holds the menu of large tiles (also reached from the brand), status, alarms, the signal stages and one group for the screen itself (network, system, updates, settings). Of the signal stages only those that the equipment has at work are listed: audio when a node reports its input, MPX when one reports the composite, RDS when one has a station name or a composite, transmitter when there is a node. While the screen does not know, all are listed, and "Show all" lists everything and is kept. The alarms page is always there, also for the alarms of something that is not listed.

The status page shows the signal chain as blocks with live meters that open their page when touched. The Audio page has needle level meters, the MPX and System pages ring gauges. When any of the data are simulated, one mark in the top right corner says so on every page.

 The colours are white, silver and blue. Stop, start and restart of a node sit apart in a caution card, and a reading that is not there shows as a dash:

| Page | What it shows | Orders |
|---|---|---|
| Status | A panel filled with the colour of the chain state, the active alarms, the nodes online, one card per node of the chain and the last minute of the audio level | |
| Audio | Input meters L and R, level, clock drift, packets received, lost and reordered, and the last minute of the level | |
| Audio processor | Input and output levels, gain and reduction of each stage, loudness, composite figures, output spectrum (below) | on and off, bypass, stages, presets |
| MPX | Meters of deviation, pilot and RDS, level, peak limiter and the last minute of the deviation. The server publishes no MPX power | |
| RDS | PI, PS and the RDS level meter | |
| Transmitter | The nodes of the server, the last orders | identify, restart, start and stop the transmission |
| Alarms | Active alarms and history; the switches of the emergency warnings and traffic messages | acknowledge, end a warning, the switches |
| Network | Wi-Fi and fixed addresses of the screen | |
| System | The screen, the server and, for an administrator or technician, the figures of the server machine | restart the screen |
| Updates | Updates of the screen (below) | install |
| Settings | Language (English, Spanish, German, French, Italian, Japanese, Chinese, Portuguese), theme (five; a new screen starts with the white, silver and blue one, and two dark ones and a high contrast one are among the rest) and brightness, server, operator, about |

## Over the USB cable

As shipped the data travel over the USB cable to the computer of the server, with no server address and no token on the screen ([USB_PROTOCOL.md](USB_PROTOCOL.md)). Every page works over it: readings, level meters, alarms, sign in, orders and the changes of the RDS texts and the power timetable, with the same confirmations and permissions, which the server decides. A session ends when the cable or the computer is gone.

With a server that has a screen token the cable needs **no sign in** (as shipped): the screen changes things as a technician, with the two touches of every change. Settings, Operator offers a PIN of 4 to 8 digits (asked again after the idle time, and locked for 30 s after five wrong ones) or a user account instead. With that session the screen also edits every adjustment of the audio processor, the RDS station (the settings the server sent last, sent again whole) and the FM frequency of a transmitter node (simulated: no transmitter hardware exists). Settings, Server chooses between the cable and the network; a screen that already had a server set keeps the network. About shows the data source, the server, its version and health, the nodes and the time the screen has been on; what cannot be shown says why.
## Audio processor

The page shows the audio processor of the server: whether it is off, bypassed or processing, the preset in use, input and output levels (RMS bar and peak mark), the gain of the automatic gain, what each band and the limiter take away, loudness, composite figures and the spectrum of the output. A stage that does not process says why and shows no figure. The entry is listed while the server has a processor.

A signed in administrator or technician, with the operator actions on, can switch the processor on and off, bypass it, switch the automatic gain, multiband, limiter and true peak, and pick a preset, each with two touches. It is off from the factory of the server. Presets are saved and deleted, and the figures of each stage are set, in Studio. The server keeps these settings and no node applies them yet; its readings are simulated.

Routes: `GET` and `PUT /api/v1/processor`.

## Changing the RDS texts and the power timetable

Two pages change something: **Edit live texts** (from the RDS page) and **Power timetable** (from the Transmitter page). Both switches are **on** from the factory and can be turned off under Settings, Operator ("Change RDS from this screen", "Change the power timetable from this screen"). Editing still needs the operator actions on (off from the factory) and an account with the role administrator or technician signed in.

* A change is made on a copy of what the server said; nothing leaves the screen until "Send changes" is touched twice. Leaving the page drops what was not sent.
* The server is read again just before writing: if it was changed elsewhere meanwhile, nothing is written over it.
* What the screen does not show (the base settings, the sources' addresses) is sent back as it was.
* What the server would refuse (a time, a date, a name used twice, a power above the configured maximum) is said on the screen and not sent.
* A choice by hand lasts from the time of the server; while the server does not tell it, it is not offered.
* The power timetable is a simulation: the server sends no power order to any node. Nothing here switches RF on.
* Sources and messages can only be switched on and off; they are added and set up in Studio. A programme too large for the screen is left to Studio.

Routes: `GET` and `PUT /api/v1/nodes/{node_id}/rds-live` and `.../power-schedule`.

## Profiles of the RDS pages

The RDS page and the page that changes the live texts have a profile: **basic** (the switch of the live texts, the station names and the radiotexts), **intermediate** (also which parts are on and the frequency), **advanced** and **complete** (also the sources, the messages and the timetable) and **rds2** (the same and the RDS2 part, which only says that no node or server takes RDS2 yet). The profile only chooses what is shown: what is hidden is kept and sent back as it was, and who may change anything does not change. It is complete as shipped and is kept with the settings of the screen.

## Alarms and main and backup

Every alarm of the system has its title and what to do in the language of the screen; the list starts with how many are critical, warning and information, and the history can be narrowed to one severity. A message made from simulated data carries a mark.

The Status page shows the main and backup chains of the server, to look at only: the leg on air, the health of each leg and why. The card can be switched off under Settings, Theme (on from the factory). Choosing a leg stays in Studio.

## Emergency warnings (EWS) and traffic messages (TMC)

While a warning is on, a strip on top of every page says so: red for an alarm, amber for a test, with the node, when it began, its time limit, how many more there are and a mark when it is simulated. The strip can be switched off for this screen (on from the factory).

The Alarms page has three switches of the server: warnings (EWS), traffic messages (TMC) and whether an operator account may start an alarm. They are read by everyone and changed by an administrator only, with two touches. "End warning" on the strip is offered to an administrator, technician or operator, also with two touches.

A warning is not started from the screen: that needs the whole RDS settings of the node and is done from Studio. It ends by itself after 30 minutes unless those settings give another limit (0: none). No receiver has been tried, and a server without these functions leaves the screen as it was.

Routes: `GET` and `PUT /api/v1/rds-alerts`, `POST /api/v1/nodes/{node_id}/rds-warning/end`.

## Graphs and empty pages

The graphs keep one point a second for the last 60 seconds, from the meter readings only (the highest of L and R for the level). A second without a current reading stays empty: the line breaks, nothing is filled in. The traces are kept in memory and start again when the server settings change or the screen restarts.

A page with nothing to show says why and what to do: no network, no server set, a server that does not answer, a refused token, an answer that is not understood or no node yet, with a button to the page where it is put right.

## Level meters

Segmented bars with peak hold: input L and R in dBFS (solid RMS, faint peak; green up to -18, amber up to -6, red above), composite deviation in kHz (red above 75), pilot and RDS in percent. A small L and R of the first node that reports its input stays in the top bar of every page; the Status, Audio, MPX, RDS and Transmitter pages show more. Marks say silence, clipping, simulated values and no data.

The readings come from `GET /api/v1/chain?detail=meters`, asked every 500 ms (Settings, Server: 250 to 2000 ms; 1000 ms at least when the other readings are asked every second, because the server limits the requests of one address). Only the bars are painted again, not the page. A figure the server does not send shows as a dash, and readings that stop changing for 4 seconds are removed. A server or node without meters leaves the pages as they were, with a note on the Audio page; a server that answers 404 is asked again every 30 s.

Password and token fields have a button that shows what is typed. The networks found by a search are listed with their signal strength. |

Figures come from `GET /api/v1/chain`, `info`, `nodes`, `alarms`, `redundancy`, and with a signed in operator `commands` and `system`, with the read token when one is set. An answer that does not follow the contract shows as no data. Simulated values are marked as such. Long lists are cut to what fits (32 active alarms, 30 history entries, 64 nodes, 8 orders) and the page says how many more there are.

## Orders

Orders are **off** until "Operator actions" is switched on under Settings, Operator. Then an account of the server with the role administrator, technician or operator signs in there (with its second factor code when it has one). The session stays in memory only: it is never stored, and it ends on sign out, on restart, when the server settings change, when the actions are switched off or after 15 minutes without a touch. The time is set on the same page (0 to 240 minutes; 0: never). Reading stays open; an order needs a new sign in.

An operator account may do everything on these pages but restart a node, which is offered to administrators and technicians only.

* Every order needs two touches on the same button, at least 0.4 s and at most 5 s apart. Leaving the page forgets the first touch.
* Nothing switches RF on by itself. Only the second touch of "Start transmission (RF)" sends `transmitter.start` with `confirm`.
* An order that cannot leave within three seconds of the second touch is dropped, not sent later.
* The server does not report whether RF is on, so the screen does not claim it. No answer to an order does not mean that nothing happened.
* The password and the session travel over plain HTTP: use a trusted network.

## Settings on a microSD card

The last section of the theme page (Settings) saves the settings of the screen to the card (`/nexuswave-settings.json`) and imports them on the same or another screen. Both switches are off as shipped:

- **Use the microSD card**: nothing touches the card while it is off. The card is mounted only for one export or import and released after it. FAT32 only (exFAT cards are not read).
- **Passwords in the copy**: with it on, a passphrase of 10 characters or more may be typed for an export or an import; it is not kept. The Wi-Fi password and the read token are then encrypted (PBKDF2-HMAC-SHA256 and ChaCha20-Poly1305). Without a passphrase the file holds neither.

The file holds the language, theme, brightness, name of the Wi-Fi network, the fixed addresses, the server and its port, the reading times, the update switches and what the screen offers and shows. It never holds the account or session of an operator. It is strict: a version, a kind of equipment and a SHA-256 over the settings (it finds damage, it is not a signature). A file that is broken, too large, of another version or of another equipment changes nothing.

An import shows every change with its old and new value; only **Apply** writes them, and not if a setting changed meanwhile. A file can close something but never open it: the update ways, the operator actions, the changes of RDS and power and a longer sign out time stay as the screen has them. A file with another server makes the screen forget its token unless the file brings one; another network name forgets the Wi-Fi password the same way. A change of the network restarts the screen, as when it is saved by hand. The file is written to a temporary name, read back and then put in place, so that a card pulled out leaves the earlier one.

Anyone at the screen can use these, as they can the rest of the settings. The settings are also kept in the flash of the board, which is not encrypted.

## Updates

Both ways are **off** until they are switched on on the Updates page. Only an image with a valid `.sig.json` is installed: Ed25519 over the component (which names the board), the version and the SHA-256, with the public key in `core/update_trust.hpp`. The image must be this program, for this board and newer than the one that runs. Installing needs two touches. A new image is kept after one minute of running and, when a network or a server is set up, once the cable or Wi-Fi has an address; with none after 5 minutes (a build option), or if it restarts before being kept, the previous one comes back.

While an image is written the screen pauses after every block (a build option, 20 ms) so that the radio and the drawing keep running. If a restart cuts an update, the Updates page says at which step and byte it stopped, until the next restart.

* **From GitHub:** "Check now" asks for the latest release of this repository and downloads `nexuswave-hmi-local-X.Y.Z-<board>.bin` and its `.sig.json`.
* **From a package sent to the screen:** "Receive a package" opens a web page on the screen for five minutes, protected by a six-digit code shown on the glass. Send the `.bin` and its `.sig.json` there, then confirm on the screen. The page is plain HTTP: the code only limits who may try, the signature decides.

Signing, on the computer that holds the private key:

```
node tools/sign_firmware.mjs --key /path/outside/the/repository.pem nexuswave-hmi-local-X.Y.Z-jc1060-rev3-newpanel.bin
```

## The cable socket

The network socket of the display is off as shipped (`CONFIG_NW_ETHERNET`): the screen uses Wi-Fi, and offers no cable. The code stays for a panel of its own on the network; a firmware built with it shows the address of the cable and takes a fixed one.

## Writing it by cable

The workflow "Firmware check (ESP32-P4)" keeps, for each chip revision, the application image and a complete image (`-complete.bin`, written at address 0). Read the revision with `python -m esptool --chip esp32p4 -p COMx chip-id`. Keep a copy of the whole flash first if the board holds another firmware that must come back:

```
python -m esptool --chip esp32p4 -p COMx -b 460800 read-flash 0x0 0x1000000 backup-16MB.bin
python -m esptool --chip esp32p4 -p COMx -b 460800 write-flash 0x0 nexuswave-hmi-local-X.Y.Z-jc1060-rev3-newpanel-complete.bin
```

Writing the copy back at address 0 returns the board to what it was.

## Not there yet

* Nothing has been tried on the board: screen, touch, cable, Wi-Fi, the server link and both ways of updating.
* The settings, with the Wi-Fi password and the read token, are kept unencrypted in the flash, and there is no PIN: whoever touches the screen can change them. An update still needs a valid signature, and an order a signed in account.
* Over the network the server is read over plain HTTP.
* The firmware of the ESP32-C6 is not updated by this program; it uses the one already on the board.
* No image is published in a release yet.

## Measuring points and listening

With a server that offers `GET /api/v1/audio/points`, the Audio page starts with two cards. The first chooses with sign buttons the audio processor or the stereo coder, and their input, output or both; after the coder the three figures of the composite signal are shown. The second listens on the speaker of the board: what arrives by the network, after the processor or after the stereo coder, one at a time, with stop and volume buttons.

Listening is **off as shipped** and needs four things: its button on this screen, the switch of the server, a signed in administrator, technician or operator (so the operator actions on), and a server that has sound. No node sends its audio yet: the only sound is made up by the simulation of the server and marked as simulated. The volume goes from 0 to 70 % of the codec (40 % from the factory). Leaving the page or signing out stops it. It works over the network and over the USB cable, where the screen link program of the computer sends the sound at 16 kHz, one channel (`docs/USB_PROTOCOL.md`).

The speaker (3 W, 4 ohm) is driven by the ES8311 codec of the board and its amplifier (I2S on GPIO 13, 12, 10 and 9, amplifier on GPIO 11, as in the maker's schematic and example). **Nothing of this has been heard on a board.**

## Clock

The time stands in the top right corner. The screen reads `GET /api/v1/time` of the server every 30 s and counts on in between. The source is chosen: internet (NTP), or the time of the computer as it is, which works with no internet. A time of the computer that it has not synchronised is shown with a small warning sign. When the server gives no time, or has not answered for 150 s, a sign stands there instead: no time is made up.

Touching it opens the time zone (the region, then the place; the first choice is the zone of the computer), the source of the time and the time server (`PUT /api/v1/time`), for a signed in administrator or technician. The server keeps the settings. It does not set the clock of the computer.

