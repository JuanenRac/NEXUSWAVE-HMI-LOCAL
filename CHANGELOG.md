# Changelog

## [Unreleased]

- Over the USB cable the screen changes things with no account, as shipped: a PIN or a user account can be asked for in Settings, Operator. Network screens sign in as before, and every change keeps its two touches. Needs a server with `NEXUSWAVE_SCREEN_TOKEN`.
- Editing as in Studio: every adjustment of the audio processor, the RDS station (PI, PS, RadioText, programme type, alternative frequencies, traffic flags, music and stereo) and the FM frequency of the transmitter. Host tests and simulator only; not tried on a board.
- Signal chain: the stage before the amplifier is the modulator, and the RDS box is "MUX Stereo + RDS" with the RDS symbol.

- Project manifest: maturity `functional` and evidence `bench`. The notes and the README files say what has been seen on real hardware and what is still simulated.
- Clock: the source of the time is chosen, internet (NTP) or the time of the computer, which is shown with a small sign when the computer has not synchronised it.
- Listening works with the USB cable as data source: the screen link program sends the sound (16 kHz, one channel) and the speaker of the board plays it, with the same switches, account and volume limit. Host tests only; not tried on a board.
- Clock in the top right corner, in the time zone chosen on the screen (IANA zones, summer time followed; the zone of the computer as shipped), with internet time on or off and its time server. The server gives the time; with no time that can be trusted the screen shows a sign instead of a time.
- Simulator: the Save and Check now buttons show their words again when held.
- Screen: the save buttons are drawn as their sign alone; holding one shows its words and saves nothing. Restart and install carry a sign beside their words and keep their second touch. Eight languages. Simulator only; not tried on a display.
- The screen works over its USB cable to the computer of the server, every page and every change included, with no server address and no token; it is the data source as shipped, and a screen that already had a server keeps the network (Settings, Server). Needs the screen link program of NEXUSWAVE-SERVER. The link on the bar is a sign with the colour of its state, and About shows the data source, the server, its version and health, the nodes and the uptime. Host tests and simulator only; not tried with a board and a cable.
- A page for the audio processor of the server: input and output levels (RMS and peak), the gain of the automatic gain and what each band and the limiter take away, loudness, composite figures and the output spectrum. A signed in administrator or technician with operator actions on can switch it on and off, bypass it, switch its stages and pick a preset, each with two touches. A stage is shown as acting only while it processes. The server keeps these settings and no node applies them yet. Eight languages. Host tests and simulator pictures only; not tried on a display.
- Audio page: meters at the input and output of the audio processor and of the stereo coder, chosen with sign buttons, from a server that offers them.
- Listening on the speaker of the board (what arrives by the network, after the processor or after the stereo coder): off as shipped, with the switch of the server and a signed in account, volume limited to 70 %, stopped on leaving the page; over the network or over the USB cable. No node sends its audio yet, so only the made up sound of the simulation can be heard. Not tried on a board.
- The cable network of the display is off as shipped (`CONFIG_NW_ETHERNET`): the screen built into the equipment does not use its socket and no longer offers the network cable; it reaches the server over Wi-Fi. The code stays for a panel of its own on the network.
- Settings on the microSD card of the display: a section at the end of the theme page writes them to `nexuswave-settings.json` and reads them back. The card and the passwords are both off from the factory. Without the passwords the file holds no secret; with them, the Wi-Fi password and the read token are encrypted with a passphrase typed each time (PBKDF2-HMAC-SHA256 and ChaCha20-Poly1305). The operator account is never written. A file that is damaged, of another version or of another kind of equipment changes nothing; a good one is shown change by change and applied only after a confirmation. A file can close something, never open it. Eight languages. Host tests and simulator pictures only; not tried on a display or with a card.
- The RDS pages have a profile chosen on the screen: basic, intermediate, advanced, complete and rds2; a lower one shows less and rds2 adds the RDS2 part, which says that no node takes it yet. It grants and switches nothing; kept with the settings, eight languages.
- The start screen stays at least 3 s, however quick the start is.

## [0.0.9] - Animated splash, visual pages and a shorter side menu

- The screen asks the server for the alarms in its own language (`?lang=`), so the messages the server knows come in it; the Japanese and Chinese fonts hold the glyphs of those sentences.
- Shared project tool: `ctest` runs with `--no-tests=error`, and the changelog is no longer merged with `merge=union`.
- The firmware build reads the built program and fails when the stack a task needs comes close to the stack it has.
- The tasks that read the server, move the level meters and receive an update package have larger stacks: what they need came close to what they had.
- A start screen with the animated logo of the brand: the waves flow, the arcs of the radio wave leave the emblem, the nodes and the glow breathe, a shine passes over the name, the FM stereo arcs pulse and the RDS arrows turn, each with the time of the drawing. A progress bar under the logo follows what is really being started.
- Menu: shorter side column (status, alarms, signal stages, one group for the screen itself), with only what the equipment has at work listed and "Show all", which is kept. A page of large tiles with a sign for each page, opened from the column or from the brand. Nothing was taken away.
- Status page: the signal chain as blocks with live meters that open their page when touched.
- Needle level meters on the Audio page, ring gauges on the MPX and System pages, large figures for the alarms and signs on the order buttons.
- About page with the version, contract, board, server, author and source.
- Simulated data are marked once, in the top right corner of every page, instead of on every card.

## [0.0.8] - Network figures, main and reserve card and clearer alarms on the screen

- Alarms page: every alarm of the system is named in the language of the screen, active and in the history, and each active one says what to do.
- Alarms page: the mark of simulated data that ends an alarm message is shown as a mark in the language of the screen instead of an English word.
- Status page: the main and backup chains of the server, read only: the leg on air, the health of each leg and why, locks and whether the choice is automatic. It can be switched off on this screen. Screen simulator and host tests only, not run on a board.
- Alarms page: the history can be narrowed to one severity.
- Alarms page: the number of active critical, warning and information alarms above the list.
- Network paths on the audio page: which path brings packets, the packets each one missed, their difference and the playout time error, with a warning while a path is silent (from a server that offers them). Not tried with two real networks.
- The alarms of the scheduled reports and of one network path down are named in the language of the screen.
- Screen pictures of the README taken again from the current screen simulator (made-up data), with new ones of the live RDS editor and the emergency warning.

### Added

- Emergency warnings (EWS) on the screen, in eight languages: a strip on every page while one is on (alarm or test, node, start, time limit, simulated mark), with "End warning" for an administrator, technician or operator. The strip can be switched off for this screen.
- Alarms page: switches of the server for warnings (EWS), traffic messages (TMC) and whether operators may start an alarm, changed by an administrator with two touches. A warning is not started from the screen. Screen simulator and host tests only, not run on a board.

## [0.0.7] - New light look, level meters and graphs on the screen

- The two editor switches of the screen (live RDS texts and power timetable) are on from the factory. Editing still needs the operator actions, off from the factory, and an administrator or technician account; a saved choice is kept.
- README (eight languages): the live RDS and power timetable editors of the screen, and the number of automated tests.
- README (eight languages): the number of automated tests is up to date.
- CI: a push starts the workflows only on `main`, so a pull request is no longer checked twice.

### Added

- **The live texts of the RDS of a node are changed from the screen** (button of the RDS page): switch of the whole and of each part, names (PS) and RadioTexts in turn, data sources and messages on or off, time slots with their names and texts, the slot chosen by hand and the typed frequency. Sent whole after two touches; a change made elsewhere meanwhile is not written over.
- **The power timetable of a transmitter is changed from the screen** (button of the Transmitter page): maximum, power outside the slots, ramp, slots by days and dates and a power by hand for some hours. A power above the configured maximum is refused before it is sent. It is a simulation, as in NEXUSWAVE-SERVER: nothing reaches a node.
- Both editors have their own switch, off from the factory, and need the operator actions and an administrator or technician account.

## [0.0.6] - New light look, level meters and graphs on the screen

### Added

- Graphs of the last minute, in eight languages: the audio level on the Status and Audio pages and the composite deviation on the MPX page. One point a second from the meter readings; a second without a reading stays empty.
- Pages with nothing to show now say why and what to do (no network, no server set, no answer, refused token, answer not understood, no node), with a button to the page where it is put right.
- A large panel on the Status page filled with the colour of the state of the chain, and a line that says there is no alarm when there is none.
- Screen simulator: every picture is checked for texts that spill out of their box or lie on each other, and the empty and offline pages are drawn in the eight languages.
- Level meters on the screen, in eight languages: segmented bars with peak hold for the input L and R, the composite deviation, the pilot and the RDS level, with marks for silence, clipping, simulated values and no data. A small L and R stays in the top bar of every page. They are read apart from the other readings (500 ms by default, a new setting on the Server page) and move without drawing the page again. With a server or node that has no meter readings the pages stay as before. Screen simulator and host tests only, not run on a board.

### Changed

- New look in white, silver and blue: a gradient bar on top with the brand sign, a blue side menu, cards with a silver edge and a soft sheen, and a band with the name of each node. A new screen now starts with this light theme; the dark themes stay and a saved choice is kept.
- The alarm mark of the bar on top is a bell with the count, and menu and meter words that were cut with dots now fit.

### Other

- README (eight languages): the number of automated tests is the one the CI of main runs, and new pictures from the screen simulator.

## [0.0.5] - New screen design and safer updates

### Changed

- New look of the screen: a top bar with the server, the chain, the alarms and the signed in account; a menu with icons by areas (monitoring, signal, equipment); cards and tiles for the readings, with a dash for a reading that is not there (pilot, deviation and MPX power are not published by the server). Screen simulator only, not run on a board.
- Stop and start of the transmission and restart of a node are in a caution card apart from "Identify", and so is the restart of the screen. What each order needs and who may give it has not changed.
- A new screen starts with the dark theme ("Deep blue"); the other four themes stay and a saved choice is kept.
- README pictures (eight languages) drawn again by the screen simulator with made-up data; the extra theme picture now shows the light theme.

## [0.0.4] - Safer updates and operator screen

### Added

- Password and token fields of the screen have a button that shows what is typed, and the Wi-Fi networks found by a search are listed with their signal strength. Screen simulator only, not run on a board.
- If a restart cuts an update, the Updates page says at which step and byte it stopped. Host tests and simulator pictures only.

### Fixed

- An update no longer writes the flash block after block with only a one tick pause, which can leave the chip reset by its watchdog in the middle of a download: it now pauses (20 ms by default) and feeds the watchdog after every block. Host tests against a simulated watchdog; not run on a board.
- A new image is no longer kept when it cannot reach the network it is set up for: with no address after 5 minutes the screen goes back to the previous one. Host tests only, not run on a board.

### Other

- CodeQL workflow: newer pinned version of the CodeQL action.
- README (eight languages): the quick facts give the number of automated tests. The list of repositories includes NEXUSWAVE-IOS.

### Changed

- The project manifest and the texts of the README files (eight languages) describe what the repository does today in place of calling it a skeleton.
- README picture of the operator page drawn again by the screen simulator: it shows the idle sign-out time.
- The signed in operator is signed out after 15 minutes without a touch. The time is set on the operator page (0 to 240 minutes; 0: never). Reading stays open; an order needs a new sign in.
- An operator account is no longer offered to restart a node; administrators and technicians are, as the server now requires. Checked by host tests and the screen simulator, not on a board.

## [0.0.3] - Screen firmware, pages, operator actions and updates

- README in eight languages brought up to date with what is on `main`, generated from NEXUSWAVE-DOCS.

### Added

- Pages for audio, MPX, RDS, transmitter, alarms and history, and system, in a menu on the left, in the eight languages. The screen now also reads the nodes, alarms, orders and system figures of the server.
- Operator actions, off until switched on: sign in with an account of the server, then acknowledge an alarm, identify or restart a node, and start or stop a transmission, each with two touches. RF is only asked on by the second touch of its own button. Not run on a board and not tried against a real transmitter.
- A change of the server settings, or switching the operator actions off, signs the operator out on the server that gave the session.
- Host tests of the orders, their two touches and the new lists; the simulator checks that no order leaves without permission and two touches.
- Pictures of the new pages (`docs/screenshots`), drawn by the screen simulator with made-up data.

- README (eight languages): describe the first screen firmware, not run on the board.

### Added

- Pictures of the screens in the README files (`docs/screenshots`), drawn by the screen simulator with made-up data; they are not photographs of the board.
- A first screen for the 7-inch board Guition JC1060P470C (ESP32-P4 with ESP32-C6): display and touch, a status page of the audio chain read from NEXUSWAVE-SERVER, and settings for language (eight), five themes (the main one white, silver and blue), brightness, Wi-Fi, fixed addresses and the server. As shipped it only reads the server; orders are the operator actions above. Not run on a board; see `docs/SCREEN.md`.
- Updates from a GitHub release or from a package sent to the screen, both off until switched on, installing only images with a valid Ed25519 signature for this board and a newer version, after two touches. `tools/sign_firmware.mjs` writes the signature file.
- Screen simulator that draws every page in the eight languages, and workflows that draw the pictures and compile the firmware for both chip revisions.
- Host tests of the settings, the themes and texts, the reading of the server, the update checks and the fonts.

### Changed

- The default port of the server is now 18190, the one NEXUSWAVE-SERVER listens on; a port already saved in the settings is kept.
- The build targets the board above with 16 MB of flash and the partition table of its two application slots.


- Screenshots in the eight READMEs, taken from the running software (`docs/screenshots/`); the captions say where the data comes from. The `Screenshots` workflow of NEXUSWAVE-DOCS takes them again.

## [0.0.2] - First release

- The firmware did not build: `sdkconfig.defaults` now declares 8 MB of flash, the smallest size that holds the partition table (the board is not chosen yet).

- Manual build workflow (`.github/workflows/firmware-build.yml`): the ESP32-P4 application and complete images, with `SHA256SUMS`, a build manifest and a build-provenance attestation. It signs and publishes nothing; the images have not run on a board.

- README (eight languages): states the two-touch confirmation, the chain status screen model and the static panel, and that nothing is drawn on a display.
- The copy of the firmware base is updated: a topic is now refused (empty) when the node identifier or the channel holds `+`, `#` or a control character; the test of the topic limits follows the new behaviour and covers those cases.
- Model of the chain status screen (`core/chain_status.hpp`): per-stage health reports are combined into one view where the worst stage wins, a report older than a limit counts as no data, and a missing stage stops the chain from showing ok without ever hiding a fault. It draws and sends nothing. The limit is read from `docs/chain_view.config.json`, with host tests and a check that the file matches the default of the model.

- The project manifest states its level of evidence (`evidence`: `none`, nothing has been shown to work on a bench or in use) and whether the repository depends on hardware (`hardware_bound`: `true`).

- Host tests of the limits and failures of the two-touch confirmation (end of the window, zero and maximum windows, a clock that goes backwards, 64-bit times).

- Host tests of the limits and failures of the command guard (the exact expiry instant, the 32-entry memory of identifiers, identifiers that differ by a trailing newline), the topic names (wildcards and slashes in the node identifier, dots in the channel) and the health state (unknown values, the worst-of rule).

- Tests of the panel: every key of the page exists in the eight languages and none is left unused, the texts are clean one-line strings, the files end with one newline, and the panel script run against a fake page (selector, language change, unknown language).

### Changed

- The banner has the same composition as in the sister ecosystem: the emblem on the left, the name, the group and the technologies.
- The name and e-mail of the author are now in the file headers and in an author section of the README in the eight languages.
- The shared validator requires `evidence` and `hardware_bound` in the project manifest.
- The workflows use the newer pinned versions of the actions they call.

## [0.0.1]

- Repository skeleton: manifest, documentation in eight languages, shared checks and CI.
- Local touch screen of operation: first minimal structure with its tests.
