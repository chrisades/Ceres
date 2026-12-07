# Ceres
Ceres is a polytrillic synthesizer where you summon alternating tones that morph into extraterrestrial soundscapes. Inspired by a mysterious 1989 audio tape recorded during a crop circle investigation, [Operation White Crow](https://www.colinandrews.net/CheesefootHead-PatDelgado.html), at Cheesefoot Head in England, Ceres can emulate the described recording and can ascend into chaotic, exploratory, and alien-like dimensions.

Built for the [Synthux Simple Touch 2](https://www.synthux.academy/store/simple-touch-2) during the Synthux Academy Residency 2026-2027 (Cohort 2).

Faceplate comming soon...

## VIDEO
[![Watch the demo](https://img.youtube.com/vi/DTg8Pl2peVQ/maxresdefault.jpg)](https://www.youtube.com/watch?v=DTg8Pl2peVQ)

## QUICK INSTALL
Download the [Binary file](https://github.com/chrisades/Ceres/releases/latest/download/Ceres.bin) and flash using the [Daisy Seed web programmer](https://flash.daisy.audio/)

## CONTROLS
<img src="touch.jpeg" width="300"/>

**Switches**
- S07-S08 - Modulation Mode (Trill-Morph | Steps | Chaos)
- S09-S10 - Morph Mode (Reso | Square | C-saw)

**Knobs**
- S30 - Tone-A
- S31 - Span-A
- S32 - Mix
- S33 - Speed
- S34 - Span-B
- S35 - Tone-B
- S36 - Modulation Depth
- S37 - Morph Amount

**Pads**
- P00 - Modulation-Invert
- P01 - Hold
- P02 - Tone-Swap
- P03...P09 - Trill Activators
- P10 - Fractalize
- P11 - Ascend

### Getting Started
 
1. Touch any of the trill activator pads (P03...P09) to start a trill
2. Turn Speed (S33) to change how fast it trills
3. Touch Hold (P01) to let trills keep playing after you let go. The LED lights up while Hold is on. Touch a trill activator pad again to stop it, or touch Hold again to stop everything.
 
## MANUAL
 
### Trill Voice

A trill consists of two tones, A and B. Each tone has its own envelope, and a clock fires each envelope over and over so the tones pulse against each other.
 
- **Tone-A / Tone-B** (S30 / S35) set the pitch of each tone. The pad you touch transposes both.
- **Span-A / Span-B** (S31 / S34) set how long each tone rings on every trigger. Short spans give blips, long spans blend into a continuous tone.
- **Speed** (S33) sets how fast the trill runs. Higher speeds squish the envelopes while lower speeds stretch them
- **Mix** (S32) crossfades between Tone-A and Tone-B, and sets the phase between their envelope triggers 
- **Tone-Swap** (P02) swaps the two tones while held: each tone takes the pitch of the other, one octave lower.
 
### Morphing
 
Morph Amount (S37) bends the waveform of each tone. There are three morph modes, selected with S09-S10:
 
- **Reso**: Simulated resonant filter sweep
- **Square**: Sine to square
- **C-saw**: Saw-like
 
### Modulation
 
Modulation Depth (S36) sets how strong the modulation is. There are three modulation routings, selected with S07-S08:
 
- **Trill-Morph**: The trill envelopes modulate the morph amount of each tone.
- **Steps**: Each tone is transposed by its own Rungler on every trill. Span-A sets the threhold for Rungler-B and Span-B sets the threshold for Rungler-A.
- **Chaos**: Similar as **Steps** but the tones now also frequency-modulate each other. Each tone's Span sets how strongly it modulates the other as well. The trill speed also drifts based on the combined output of each Rungler.
 
**Modulation-Invert** (P00) momentarily glides the modulation depth to its inverse.
 
### Fractalize
 
Hold P10.
 
- Momentarily adds a dual delay line and conditional tone triggering.
- Speed (S33) controls the delay times.
- Mix (S32) controls the feedback levels.
 
### Ascend
 
Hold P11.
 
- Momentarily mixes each trill voice into dual bandpass filters over white noise. An XOR output signal of the two tones is slightly present.
- Tone-A (S30) and Tone-B (S35) control the center frequency of each bandpass.
- Span-A (S31) and Span-B (S34) control the widths of each bandpass.

## BUILD PREREQUISITES
- [Daisy Toolchain](https://docs.daisy.audio/tutorials/cpp-dev-env/) (ARM GCC + make)
- **Windows:** use [Git Bash](https://git-scm.com/downloads) to run the commands below

## PROJECT SETUP
```shell
$ git clone --recurse-submodules https://github.com/chrisades/Ceres.git
$ make libs -j8
$ make clean; make -j8
```

If you already have the repo cloned without submodules, run this first:
```shell
$ git submodule update --init --recursive
```

## UPLOAD
```shell
$ make program-dfu
```

> [!NOTE]
> When tweaking code, run `make clean && make` for a full rebuild, or just `make` for an incremental rebuild (only recompiles changed files). The compiled binary is placed in the `build/` folder as `Ceres.bin`.