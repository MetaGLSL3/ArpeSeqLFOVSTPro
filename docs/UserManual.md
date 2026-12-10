# ArpeSeqLFOVST Pro User Manual

ArpeSeqLFOVST Pro is an audio effect that moves your sound in small, tempo-synced steps. Three independent lanes modulate a short delay, a filter and the stereo position. Each lane has its own length and subdivision, so the lanes drift against each other and come back together.

## Signal flow

Input → Delay → Filter → Pan → Mix → Output

The plug-in reports a latency of 1 sample, which your host compensates.

## Header

| Control | Function |
|---|---|
| Presets | Loads a preset from `Documents\ArpeSeqLFOVST Pro\Presets` |
| Save | Saves the current settings as a preset in the same folder |
| Tempo | Internal tempo, 20 to 300 BPM. Shown in the standalone application only |
| Mix | Balance between the dry and the processed signal, 0 to 100 % |
| Output | Output level, -24 to +12 dB |
| Seed | 0 to 999. Selects the variation of the Logistic and Lorenz shapes |
| Bypass | Passes the input through unchanged |
| About (i) | Version, owner, license and third-party notices. Press Escape to close it |

## Lane controls

The Delay, Filter and Pan lanes share these controls.

| Control | Function |
|---|---|
| Enable | Turns the lane on or off with a short crossfade |
| Shape | The modulation curve, see below |
| Subdivision | Length of one step: 1/4, 1/8, 1/8 dotted, 1/8 triplet, 1/16, 1/16 dotted, 1/16 triplet, 1/16 quintuplet, 1/16 septuplet or 1/32 |
| Length | Number of steps in one cycle, 1 to 32 |
| Swing | 50 % is straight. Higher values delay every off-beat step, up to 75 % |
| Phase | Shifts the reading position inside the cycle. 25 % on 16 steps starts at step 5 |
| Tension | Roundness of the Bezier shape. 0 % is a straight line, 100 % eases in and out |
| Smooth | Smoothing time of the modulation, 1 to 200 ms |

### Shapes

| Shape | Behaviour |
|---|---|
| Sine, Triangle, Saw, Square | One period per cycle |
| Steps | One value per step, taken from the bars |
| Bezier | Curved transitions between the bar values |
| Logistic | One chaotic value per step, repeating with the lane length |
| Lorenz | A smooth, irregular curve from the Lorenz attractor |

### Curve view

The view shows one cycle of the lane and a playhead. In the Steps and Bezier shapes, drag the bars to set the value of each step. With the keyboard, use Left and Right to choose a step and Up and Down to change its value.

## Delay lane

| Control | Function |
|---|---|
| Base | Fixed delay, 0 to 35 ms |
| Depth | Delay added by the curve, 0 to 35 ms |

The total delay is limited to 35 ms.

## Filter lane

| Control | Function |
|---|---|
| Filter type | Low-pass, High-pass or Band-pass |
| Cutoff | Centre frequency, 20 Hz to 20 kHz |
| Resonance | 0.5 to 10. High values can raise the level considerably |
| Depth | Range swept around the cutoff, 0 to 4 octaves |

## Pan lane

| Control | Function |
|---|---|
| Centre | Resting position, -1 (left) to 1 (right) |
| Depth | Width of the movement, 0 to 1 |

The pan lane has no effect on a mono output. A channel panned hard to one side is 3 dB louder than at the centre.

## Window

Drag the lower right corner to resize the window from 75 % to 200 %. The size is stored with your project.

## Factory presets

Sixteen presets in four families: Humanize, Swing, Motion and Chaos.

## Standalone application

The standalone application processes your audio input with its own internal tempo. The input is muted at start to prevent feedback. Open **Options**, then **Audio/MIDI Settings**, choose your devices and clear the mute option. Use headphones to avoid feedback.
