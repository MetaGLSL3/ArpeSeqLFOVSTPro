# Using ArpeSeqLFOVST Pro in a DAW

## Installation

The installer copies the VST3 plug-in to `C:\Program Files\Common Files\VST3`. Most hosts scan this folder automatically. If the plug-in does not appear, start a new plug-in scan from your host's settings.

## Adding the plug-in

ArpeSeqLFOVST Pro is an audio **effect**. Insert it on an audio track, an instrument track after the instrument, or a bus. It supports mono to mono, mono to stereo and stereo to stereo.

## Tempo and position

- While the host is playing, the lanes follow its tempo and song position.
- While the host is stopped, the lanes keep running at the host tempo.

## Automation

Every control is automatable, including the 32 step values of each lane. When automating the Seed during an offline render, the new variation applies from the block that carries the change.

## Latency

The plug-in reports 1 sample of latency. Hosts with delay compensation handle it automatically.
