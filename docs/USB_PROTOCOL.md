# USB protocol

The screen and the computer of the server talk over the native USB port of the board (USB Serial/JTAG); the console stays on the serial UART. On the computer runs the screen link program of NEXUSWAVE-SERVER. The screen asks, the program asks the server and answers; nothing is sent to a screen that has not spoken.

## Frames

One frame is one line: `~`, the CRC-32 of the document in 8 lower case hex digits, a space, one JSON object and a line feed, 4096 bytes at most. Other lines, damaged lines and longer lines are ignored.

| From the screen | From the computer | Meaning |
|---|---|---|
| `{"t":"hello","v":1}` every second | `{"t":"ready","v":1,"audio":1}` | the link starts; `audio` says that the program carries sound |
| `{"t":"ping"}` every 2 s | `{"t":"pong"}` | after 6 s of silence the link is lost |
| `{"t":"req","id":n,"m":..,"p":..,"a":..,"b":..,"more":..}` | | a request: method (`GET`, `POST`, `PUT`), path, authorization, piece of the body. Later pieces carry `id`, `b` and `more` |
| | `{"t":"res","id":n,"s":..,"d":..,"b":..,"more":..}` | the answer: status (0: none), time of the server in ms, piece of the body |
| `{"t":"listen","id":n,"point":..,"a":..}` | | listen to `stream`, `processor` or `coder` with the authorization of the signed in account; an empty point stops |
| | `{"t":"audio","id":n,"d":..}` | 80 ms of sound in base64: 16 kHz, one channel, 16 bit |
| | `{"t":"audio_end","id":n,"reason":..}` | the sound ended and why |

The screen holds at most half a second of sound and drops what is older. It gives up after 4 s without any.

## Limits and times

A piece of a body has 600 bytes at most and never cuts a character; a request body 32 KiB, an answer 64 KiB. At most four requests wait at the same time. A read waits 4 s and a change 11 s. A change with no answer is shown as "no answer": it may or may not have happened.

Only `/api/v1/` and `/healthz` can be asked. A read with an empty authorization gets the read token of the server, added by the program; a change never gets a token it did not bring.
