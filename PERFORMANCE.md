# Performance

**Six iPhone-sized streams run at 59 frames per second each, in one terminal pane, using about 15% of one CPU core.** The streams were sent at 60. When four screens are still, coven uses about 1% of a core.

These numbers come from a test server, not from real simulators. The server sends eight app-like screens at an iPhone's full 1206×2622 resolution, as JPEGs of about 450 KB, using the parts of serve-sim's protocol that coven uses.

## Speed by number of phones

| Phones | Sent to each | Drawn from each | coven's CPU, as a share of one core |
|---|---|---|---|
| 1 | 60 fps | 59 fps | 4% |
| 2 | 60 fps | 59 fps | 6% |
| 4 | 60 fps | 59 fps | 11–13% |
| 6 | 60 fps | 59 fps | 15% |
| 1 | 240 fps | 236 fps | 11% |
| 4 | 240 fps | 63 fps | 28% |
| 4, still screens | 5 fps | none needed | 1% |

The terminal is now the limit. Rex used another 50% to 150% of a core in the 60 fps runs, far more than coven. On a busy machine, four phones fell to between 43 and 50 fps while coven was still decoding all 60.

"Drawn" means Rex confirmed that it had taken the picture. It doesn't prove that each one was painted on the display.

## Delay

Measured with one large phone at 60 fps and a script in place of the terminal, which leaves out the terminal's own delay:

| | Median | 95th percentile |
|---|---|---|
| Click to the phone's input connection | 2.4 ms | 4.3 ms |
| Picture sent to draw command | 4.4 ms | 5.1 ms |

## What made it fast

- **Hardware decoding.** The Mac's video hardware decodes each JPEG and shrinks it to the size shown. That took four phones at 60 fps from about 125% of a core to about 12%.
- **Shared memory.** Handing a half-size picture to the terminal takes 0.15 ms, down from 3.2 ms with a plain file. The first version used Blood's `Fs.write`, which waits for the disk and held four phones to 32 fps.
- **Skipping repeats.** serve-sim keeps sending a still screen five times a second. coven drops pictures identical to the last one.

If the hardware refuses a picture, coven decodes it in software. For half size it decodes at full size and averages each 2×2 block, because Blood's decoder takes 9.3 ms to produce a half-size picture but 5.3 ms for a full-size one.

`--inline` compresses pictures and sends them through the terminal instead. It also reached 59 fps with four phones, using about 60% of a core.

## Limits of these numbers

- Real simulators haven't been tested. They also need CPU and memory of their own, which isn't counted here.
- The speed table is from an 80×24 pane. A larger pane shows larger phones, which cost more to decode and draw.
- Each speed run measured CPU over four seconds, on a laptop in normal use. Most were run once or twice.
- CPU use doesn't show the work done by the video hardware itself.

Measured on 27 December 2026 on an Apple M5 Pro with 24 GB of memory, on battery, with macOS 27.0.1, Rex 1.0.1 and Blood 0.0.25.
