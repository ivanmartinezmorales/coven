# Performance

**Four iPhone-sized streams run at 59 frames per second each, in one terminal pane, using about 1.3 CPU cores.** The streams were sent at 60. When all four screens are still, coven uses about 1% of one core.

These numbers come from a test server, not from real simulators. The server sends eight app-like screens at an iPhone's full 1206×2622 resolution, as JPEGs of about 450 KB, using the parts of serve-sim's protocol that coven uses.

## Speed by number of phones

| Phones | Sent to each | Drawn from each | coven's CPU |
|---|---|---|---|
| 1 | 60 fps | 59 fps | 0.4 cores |
| 2 | 60 fps | 59 fps | 0.8 cores |
| 4 | 60 fps | 59 fps | 1.3 cores |
| 6 | 60 fps | 52–54 fps | 1.9–2.0 cores |
| 1 | 240 fps | 149 fps | 1.1 cores |
| 4 | 240 fps | 73–74 fps | 4.1 cores |
| 4, still screens | 5 fps | none needed | 0.01 cores |

The terminal does work too: Rex used another 1.1 to 2.1 cores in the 60 fps runs.

"Drawn" means Rex confirmed that it had taken the picture. It doesn't prove that each one was painted on the display.

## Delay

Measured with one large phone at 60 fps and a script in place of the terminal, which leaves out the terminal's own delay:

| | Median | 95th percentile |
|---|---|---|
| Click to the phone's input connection | 2.6 ms | 4.6 ms |
| Picture sent to draw command | 6.9 ms | 7.7 ms |

## Where the time goes

Decoding the JPEG is nearly all of it. From a received JPEG to the draw command, one picture takes 5.9 ms on one core when the phone is about 1300 pixels tall in the terminal, and 4.8 ms when it is about 650.

Four changes got it there:

- **No waiting for the disk.** Pictures first went to the terminal in temporary files written with Blood's `Fs.write`, which makes a file crash-safe. That cost at least 13 ms per picture and held four phones to 32 fps.
- **Shared memory instead of files.** Handing over a half-size picture takes 0.15 ms, down from 3.2 ms with a plain file.
- **Halving after decoding.** Blood's decoder takes 9.3 ms to produce a half-size picture but 5.3 ms for a full-size one. coven decodes at full size and averages each 2×2 block itself.
- **Skipping repeats.** serve-sim keeps sending a still screen five times a second. coven drops pictures identical to the last one, which cut four still phones from 11.5% to 0.9% of a core.

`--inline` compresses pictures and sends them through the terminal instead. It also reached 59 fps with four phones, using 1.6 cores.

## Limits of these numbers

- Real simulators haven't been tested. They also need CPU and memory of their own, which isn't counted here.
- The speed table is from an 80×24 pane. A larger pane shows larger phones, which cost more to decode and draw.
- Each speed run measured CPU over four seconds, on a laptop in normal use. Most were run once or twice.
- Small phones still cost a full-size decode, because serve-sim can't send smaller live pictures.

Measured on 27 December 2026 on an Apple M5 Pro with 24 GB of memory, on battery, with macOS 27.0.1, Rex 1.0.1 and Blood 0.0.25.
