# coven

Live iOS simulators, side by side in one terminal pane. Click, drag, scroll and type into any of them, or into all of them at once.

Written in [Blood](https://github.com/anomalyco/blood). [serve-sim](https://github.com/EvanBacon/serve-sim) captures the simulators and delivers the input; coven draws them in the terminal.

## Status

Early. It has been tested against coven's own stand-in server (`--demo`), which copies the parts of serve-sim's protocol that coven uses. **It has not been tested with a real simulator yet.**

Tested in the Rex terminal on an Apple Silicon Mac. It should work in other terminals that support the [Kitty graphics protocol](https://sw.kovidgoyal.net/kitty/graphics-protocol/), but none have been tried.

## Try it without a simulator

You need Blood 0.0.25 and Clang 16 or later.

```sh
git clone https://github.com/ivanmartinezmorales/coven
cd coven
blood build -o ./coven
./coven --demo 3
```

Touches leave a yellow dot, and typing changes a phone's colour.

## Use it with simulators

You need Xcode with an iOS runtime, and Node 20 or later.

```sh
xcrun simctl boot "iPhone 17"     # repeat for each phone you want
npx serve-sim                     # leave this running
./coven                           # in another pane
```

| Option | What it does |
|---|---|
| `--url URL` | Use a serve-sim other than `http://127.0.0.1:3200`. The host must be an IP address. |
| `--demo [N]` | Show N drawn phones, 2 by default and 6 at most. |
| `--inline` | Send pictures through the terminal instead of shared memory, for use over SSH. |
| `--stats` | Print how many pictures were drawn on the way out. |

| Input | What it does |
|---|---|
| Click, drag, scroll | Goes to the phone under the mouse. A click also selects it. |
| Typing, paste | Goes to the selected phone, as US keyboard keys. Other characters are skipped. |
| Ctrl+N | Select the next phone. |
| Ctrl+O | Press the home button. |
| Ctrl+B | Send everything to every phone. Press again to stop. |
| Ctrl+Q or Ctrl+C | Quit. |

## How it works

Each phone has one task that reads its MJPEG stream and one that sends its input. The Mac's video hardware decodes each picture and shrinks it to the size it is shown at. Pictures reach the terminal through shared memory, and are skipped when the screen hasn't changed. In Rex, only the rows that changed are sent, compressed. A phone's next picture is sent only after the terminal confirms the last one, and pictures that arrive in between are dropped, so a slow terminal never falls behind.

In tests with iPhone-sized pictures, six scrolling streams ran at 59 frames per second each, using about a quarter of one CPU core. [PERFORMANCE.md](PERFORMANCE.md) has the measurements and their limits.

Quit with Ctrl+Q rather than closing the pane: closing it could leave up to one picture per phone in shared memory until you restart.

## Work on it

```sh
blood test     # includes an end-to-end run against the stand-in server
blood check
blood lint
```

Blood is pre-alpha and changes between releases, so `package.blood` pins the compiler version.

## Licence

MIT
