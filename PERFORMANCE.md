# Performance

**Four iPhone-sized streams run at 59 frames per second each, in one terminal pane, using about 1.3 CPU cores.** The streams were sent at 60.

These numbers come from a test server, not from real simulators. The server sends eight app-like screens at an iPhone's full 1206×2622 resolution, as JPEGs of about 450 KB, using the parts of serve-sim's protocol that coven uses.

## Speed by number of phones

| Phones | Sent to each | Drawn from each | coven's CPU |
|---|---|---|---|
| 1 | 60 fps | 59 fps | 0.6 cores |
| 2 | 60 fps | 59–60 fps | 1.3 cores |
| 4 | 60 fps | 59 fps | 1.3–1.4 cores |
| 6 | 60 fps | 47 fps | 2.1 cores |
| 1 | 240 fps | 105 fps | 1.1 cores |
| 4 | 240 fps | 65 fps | 4.2 cores |

Four phones cost about the same as two because each is drawn smaller, and coven decodes only the detail it needs. The terminal does work too: Rex used another 1.1 to 1.3 cores with four phones at 60 fps.

"Drawn" means Rex confirmed that it had taken the picture. It doesn't prove that each one was painted on the display.

## Delay

Measured with one large phone and a script in place of the terminal, which leaves out the terminal's own delay:

| | Median | 95th percentile |
|---|---|---|
| Click to the phone's input connection | 2.4 ms | 4.6 ms |
| Picture sent to draw command | 21.8 ms | 25.0 ms |

## The slow part wasn't the decoder

The first version managed only 32 fps with four phones. Decoding looked like the obvious cause, but timing each step showed otherwise:

| Step, for one full-size picture | Median |
|---|---|
| Decode the JPEG | 5.5 ms |
| Write the pixels with Blood's `Fs.write` | 21.6 ms |
| Write the pixels to a plain new file | 3.7 ms |

coven hands each picture to the terminal in a temporary file. `Fs.write` makes a file crash-safe, which cost at least 13 ms even for a small picture. These files live for a few milliseconds, so that safety is wasted. Switching to a plain write took four phones from 32 to 59 fps.

`--inline` compresses pictures and sends them through the terminal instead. It also reached 59 fps with four phones, using 1.7 cores.

## Limits of these numbers

- Real simulators haven't been tested. They also need CPU and memory of their own, which isn't counted here.
- The speed table is from an 80×24 pane. A larger pane shows larger phones, which cost more to decode and draw.
- Each speed run measured CPU over four seconds, on a laptop in normal use. Most were run once.

Measured on 27 December 2026 on an Apple M5 Pro with 24 GB of memory, on battery, with macOS 27.0.1, Rex 1.0.1 and Blood 0.0.25.
