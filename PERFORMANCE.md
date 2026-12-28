# Performance

**Six iPhone-sized streams run at 59 frames per second each in one Rex pane. While all six scroll, coven uses about a quarter of one CPU core and Rex about half of one.** The streams were sent at 60.

These numbers come from a test server, not from real simulators. The server sends app-like screens at an iPhone's full 1206×2622 resolution, as JPEGs, using the parts of serve-sim's protocol that coven uses.

## Speed by number of phones

CPU is a share of one core. "Scrolling" changes nearly the whole screen in every picture. "Typing" changes one card.

| Phones | Screen | Sent to each | Drawn from each | coven's CPU | Rex's CPU |
|---|---|---|---|---|---|
| 1 | Scrolling | 60 fps | 59 fps | 9% | 25% |
| 2 | Scrolling | 60 fps | 60 fps | 16% | 43% |
| 4 | Scrolling | 60 fps | 60 fps | 30% | 70% |
| 6 | Scrolling | 60 fps | 59 fps | 26% | 53% |
| 4 | Typing | 60 fps | 59 fps | 13% | 20% |
| 6 | Typing | 60 fps | 59 fps | 16% | 22% |
| 4 | Still | 5 fps | none needed | 1% | 8% |
| 1 | Scrolling | 240 fps | 237 fps | 30% | 78% |
| 4 | Scrolling | 240 fps | 212 fps | 112% | 197% |

"Drawn" means Rex confirmed that it had taken the picture. It doesn't prove that each one was painted on the display.

## Delay

Measured with one large phone at 60 fps and a script in place of the terminal, which leaves out the terminal's own delay:

| | Median | 95th percentile |
|---|---|---|
| Click to the phone's input connection | 2.4 ms | 4.2 ms |
| Picture sent to draw command, in Rex | 9.0 ms | 9.3 ms |
| Picture sent to draw command, in other terminals | 4.4 ms | 4.8 ms |

The Rex figure is higher because coven compresses the picture first. That saves Rex more time than it costs, as the next section shows.

## Rex was the bottleneck

Once coven was fast, Rex used about ten times more CPU than coven did. Profiling showed why. Rex's server passes each picture on to its app, and it compresses the picture first, on one thread. For a 604×1312 picture that compression took about 12 of the 15 ms of CPU time that the server spent.

Rex passes on pictures that arrive compressed without compressing them again. So in Rex, coven puts lightly compressed pixels in shared memory, which the Kitty graphics protocol allows:

| How a 604×1312 picture is sent | Rex server's CPU | Pictures per second |
|---|---|---|
| Plain pixels in shared memory | 15.1 ms | 195 |
| Compressed, through the pane | 6.1 ms | 171 |
| Compressed, in shared memory | 1.7 ms | 645–670 |
| Compressed, only a changed strip of 120 rows | 0.3 ms | 1,326 |

coven also sends only the rows that changed. Together, these took Rex from 135–140% of a core to 70% with four phones scrolling, and to 20% with four phones typing. Other terminals get plain pixels, because they may not have this cost.

## What else made it fast

- **Hardware decoding.** The Mac's video hardware decodes each JPEG and shrinks it to the size shown. That took four phones at 60 fps from about 125% of a core to about 12%, before compression was added.
- **Shared memory.** Handing a half-size picture to the terminal takes 0.15 ms, down from 3.2 ms with a plain file. The first version used Blood's `Fs.write`, which waits for the disk and held four phones to 32 fps.
- **Skipping repeats.** serve-sim keeps sending a still screen five times a second. coven drops pictures identical to the last one.

If the hardware refuses a picture, coven decodes it in software.

## Limits of these numbers

- Real simulators haven't been tested. They also need CPU and memory of their own, which isn't counted here.
- The speed table is from an 80×24 pane. A larger pane shows larger phones, which cost more to decode and draw.
- Each speed run measured CPU over four seconds, on a laptop in normal use. Most were run once or twice.
- CPU use doesn't show the work done by the video hardware itself.

Measured on 27 December 2026 on an Apple M5 Pro with 24 GB of memory, on battery, with macOS 27.0.1, Rex 1.0.2 and Blood 0.0.25.
