# terminal: type on a web page, read it on the oscilloscope

Status: approved.

## Why

The result is video for social media: a screen recording of the typing next to a video of the oscilloscope. So the letters must appear without a visible delay, and both the page and the picture must look good on camera.

It also answers an open question from the README: does the picture stay steady while the ESP32 uses WiFi? There is no separate test for that. This sketch is the test.

## Goals

- Flash once, then change the text from a browser.
- Two modes: LIVE sends each change at once, SEND sends the finished text.
- The limit of 3 rows with 10 characters is visible on the page, and all 30 characters fit on the oscilloscope.
- A military font with A to Z, 0 to 9 and `. , ! ? - :`.

## Not goals

- Saving the text over a restart, slides, animation, the magnet sensor.
- A login. Everyone in the home network can change the text.
- Typing on a phone. The page is for a computer with a keyboard.
- Keeping several open pages in sync. The last message wins.

It has failed if the letters come late or the picture shakes while typing, even if everything else works.

## Approaches

| | Trade-off |
|---|---|
| **WebSocket (chosen)** | Lowest delay, messages stay in order. The page must reconnect by itself. |
| HTTP request per key | Simplest, works with `curl`. Fast typing needs extra code to keep the order. |
| Board reads from a server | Works from anywhere, but needs a second program. |

Chosen because smooth typing is the point of the video. The framework stays Arduino, with the web server of ESP-IDF (`esp_http_server`), which is included and has WebSocket support switched on. No new library.

## The page

Look: "green terminal". Almost black background, green letters (`#63ff9d`), the cursor is a filled green cell. The letters have the same shapes as on the oscilloscope.

```
 H  E  L  L  O  _  _  _  _  _
 W  O  R  L  D  _  _  _  _  _
 █  _  _  _  _  _  _  _  _  _

 [LIVE] [SEND]      [CLEAR] [TRANSMIT]
```

- There are always 30 cells. Typing fills the cell at the cursor and moves one cell on, also from the end of a row to the next row. In the last cell the cursor stays.
- Lowercase becomes uppercase. A character without a shape does nothing.
- Space empties the cell and moves one cell on.
- Backspace moves one cell back and empties that cell, also from the start of a row to the end of the row above. If the last of the 30 cells is filled, it empties that one first.
- Enter moves to the start of the next row. In the last row it does nothing.
- A click or the arrow keys also move the cursor.
- The keys do the same in both modes.
- CLEAR empties all cells and moves the cursor to the first one.
- **LIVE** (default): every change is sent at once, also CLEAR. TRANSMIT is disabled.
- **SEND**: nothing is sent until you press TRANSMIT. TRANSMIT is enabled only if the text differs from the last one sent. Changing from SEND to LIVE sends the text at once.
- When the page opens, it shows the text that is on the oscilloscope.
- If the connection is lost, the page shows `NO LINK` and tries again every second. You can still type. After that, LIVE sends the current text, and SEND enables TRANSMIT.

## The oscilloscope

- Ten characters per row at x = 7 + 25 × column, baselines at y = 176, 106 and 36. One grid step is 4.25 wide and 5.5 high. A row needs 242 of 256 units.
- While connecting: `WIFI...`. If there is no connection after 15 seconds: `NO WIFI`, and it keeps trying.
- When connected, until the first message arrives: `READY` and the IP address in two rows, for example `192.168.` and `1.42`. The address is also printed to the serial monitor.
- If WiFi is lost later, the last text stays and the board reconnects.
- Empty text: a short line at the bottom of the first cell, like a cursor. The beam cannot be switched off, and today `Scope` keeps the old picture if there are no lines, so CLEAR would seem to do nothing.

## Font

The shapes are the ones from mockup "A. Military": cut corners, slashed zero, serifs on `I`. On a grid with x 0 to 4 and y 0 to 8, a slash starts a new stroke:

```
A 00 06 28 46 40/03 43                       S 01 10 30 41 43 34 14 05 07 18 38 47
B 00 08 38 47 45 34 04/34 43 41 30 00        T 20 28/08 48
C 47 38 18 07 01 10 30 41                    U 08 01 10 30 41 48
D 00 08 28 46 42 20 00                       V 08 20 48
E 40 00 08 48/04 34                          W 08 10 24 30 48
F 00 08 48/04 34                             X 00 48/08 40
G 47 38 18 07 01 10 30 41 44 24              Y 08 24 48/24 20
H 00 08/40 48/04 44                          Z 08 48 00 40
I 10 30/20 28/18 38                          0 10 01 07 18 38 47 41 30 10/12 36
J 01 10 30 41 48                             1 17 28 20/10 30
K 00 08/48 04 40                             2 07 18 38 47 45 00 40
L 08 00 40                                   3 07 18 38 47 45 34 14/34 43 41 30 10 01
M 00 08 25 48 40                             4 30 38 02 42
N 00 08 40 48                                5 48 08 05 35 44 41 30 10 01
O 10 01 07 18 38 47 41 30 10                 6 47 38 18 07 01 10 30 41 43 34 04
P 00 08 38 47 45 34 04                       7 08 48 10
Q 10 01 07 18 38 47 41 30 10/22 40           8 14 05 07 18 38 47 45 34 14 03 01 10 30 41 43 34
R 00 08 38 47 45 34 04/24 40                 9 01 10 30 41 47 38 18 07 05 14 44
. 10 11 21 20 10    , 21 10    ! 28 23/21 20    ? 07 18 38 47 45 24 23/21 20
- 14 34             : 25 26/21 22
```

These are the shapes, not the drawing order. In the firmware each character goes back over its own lines where needed, as in `lib/Glyphs`, and ends on the baseline. `Q`, `0`, `!` and `?` need a jump, but its dot falls on a line of the character. Only `-` and `:` can leave a visible dot.

It is a second font. `phrase` and `flipbook` keep the current shapes.

The firmware table is the only copy: the page loads the shapes from the board.

## Firmware

- New sketch `src/terminal/` with its own environment, like the others.
- The WiFi name and password are in `src/terminal/credentials.h`, which git ignores. `credentials.h.template` is in git.
- The page is one file, `src/terminal/index.html`, without external fonts or scripts. PlatformIO embeds it in the firmware (`board_build.embed_txtfiles`), so there is no generated header.

| Address | Answer |
|---|---|
| `GET /` | the page |
| `GET /font` | JSON: character → path |
| `GET /text` | the current 30 characters; spaces if no message has arrived yet |
| `/ws` | WebSocket, page to board |

**Message**: always all 30 characters, row by row, filled with spaces. A lost message is repaired by the next one. The board ignores a message with another length or with an unknown character.

**Two cores**: WiFi and the web server run on core 0, drawing runs in `loop()` on core 1. The server only stores the new text, protected by a lock. `loop()` copies it and builds the lines. WiFi power saving is off, because it delays messages.

**Scope**: `MAX_LINES` grows from 320, so that 30 times the longest character fits.

## Risks

- **WiFi disturbs the picture.** WiFi takes short pulses of current, and the DAC output depends on the supply voltage. If lines shake, try lower WiFi transmit power first, then a capacitor at the supply.
- **Stray dots.** Free text cannot be aligned by hand as in `phrase`, so a jump between rows can leave a faint dot. Accepted, unless it is ugly on video.
- **Full screens look dotted.** 2000 points are shared by all lines. If 30 characters look too thin, raise the point rate.

## Done when

1. `pio run` succeeds for `terminal` and for all other environments.
2. In a browser: typing, cursor keys, CLEAR, both modes, reload and reconnect work as described.
3. On the oscilloscope, checked by the user: all 42 characters are readable, 30 characters fit, and the picture stays steady during fast typing in LIVE.
4. The README describes `terminal`, and its idea "Change the picture without flashing" says that step 1 is done and what the WiFi test showed.

## Left to the builder

File split, names, the lock type, drawing order inside each character, page layout details that the mockup does not show.
