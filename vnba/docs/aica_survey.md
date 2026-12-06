# AICA sound chip survey (phase 2, milestone 4)

What the game's sound driver (Sega's, running on the AICA's ARM7) uses, measured over the
attract mode plus a scripted match (`input2.txt`, 12,100 frames) with
`VNBA_AICA_SURVEY=<file>` (hooks in Flycast's AICA modules: build with
`VNBA_OWN_SOUND_CHIP=OFF` to use it).

| Feature | Use |
|---|---|
| Sample formats | ADPCM (most notes), 16-bit PCM, 8-bit PCM; all looping except some 16-bit one-shots |
| Noise (SSCTL), loop/decay link (LPSLNK) | not used |
| Amplitude envelope | yes; key rate scaling (KRS) 0 |
| Low-pass filter | on in ~20% of the notes (Q 4) |
| LFOs | programmed with depth 0 (no audible effect; still stepped) |
| Pan / direct level | yes |
| DSP sends | yes (IMXL up to 14, ISEL 0) |
| DSP program | written by the game (an effect, such as reverb); runs only with the DSP option on |
| Timers | timer B only; its interrupt is the only one the sound CPU takes |
| DMA (internal, G2) | not used |
| MIDI | not used |

The DSP only runs when the frontend enables it (`reicast_enable_dsp`): Flycast's default is
off, so the program had always played without the effects. The own program now enables it
(Audio > "Sound effects (DSP)", on by default), as on the arcade board.

## The project's sound chip

* `core/vnba/sound/vnba_arm7_core.h`, `vnba_arm7.cpp`: ARM7 interpreter (CMake
  `VNBA_OWN_SOUND_CPU`). Checked instruction by instruction against Flycast's ARM interpreter
  with the differential fuzzer `vnba/tools/arm7_fuzz/run.sh` (3 million random instructions on
  random states, plus FIQ entries: registers, modes, memory accesses and cycles identical).
  Timing is the interpreter's (6 cycles per instruction plus extras); Flycast's x86-64 build
  used its recompiler, whose timing differs: the sound (and the game, which waits for the sound
  CPU) runs slightly differently from frame 241 on, equally valid.
* `vnba_aica.cpp`: registers, timers, interrupt controllers (sound CPU FIQ through the level
  encoder, SH-4 SPU interrupt), internal DMA, the per-sample tick.
* `vnba_aica_channels.cpp`: the 64 channels (sample decoding, loops, envelopes, filter, LFOs,
  attenuation and pan) and the output mix.
* `vnba_aica_dsp.cpp`: the effects DSP.
* CMake `VNBA_OWN_SOUND_CHIP` (`OFF`: Flycast's, for comparison). Save state format unchanged.

## Validation

`lr_headless` with `LR_AUDIO_DUMP=<file>` (raw 16-bit stereo) and `LR_RAMHASH`:

* Own ARM7 vs Flycast's ARM interpreter (`-DFEAT_AREC=DYNAREC_NONE`): RAM identical every frame,
  audio identical byte for byte over the whole session (3 min 47 s).
* Own AICA (registers, timers, interrupts, channels) on top: identical again over the session.
* Own DSP vs Flycast's DSP, both enabled: identical over 4,000 frames.
* Save / load: with the own modules a state reloads into exactly the same game (0 of 300
  frames differ); with Flycast's ARM recompiler 299 of 300 differed.
* Speed: the interpreters cost about the same as Flycast's recompilers here.
