# Changelog

## 0.1.1 (2026-12-26)

- The music was an octave too low. The instrument bank (Freedoom's, in the format of Doom) counts its
  notes an octave below MIDI, and the player did not add that octave. Measured on the PC: note 69 (440 Hz)
  sounded at 440 Hz for 42 of the 128 instruments and at 220 Hz for 59; now 92 sound at 440 Hz. On the badge a microphone
  heard one held note 69 at 440.0 Hz.

## 0.1.0 (2026-12-26)

The first release.

- OpenTTD 1.0.5 with the 8-bit blitter at 800x480, or at 400x240 doubled.
- The built-in keyboard, the pointer by keys, a USB mouse with right-drag and wheel, a USB keyboard.
- Sound effects (OpenSFX) and music (OpenMSX through an emulated OPL3 chip); the volume keys, kept in
  `volume.txt`.
- Computer players: built in, none by default, at most two.
- Save and load on the SD card.
- Install and play: the app repository installs the engine (`openttd.plg`), OpenTTD's data files and the
  free sets OpenGFX 0.4.7, OpenSFX 1.0.3 (made smaller) and OpenMSX 0.4.2 with the app, in
  `/sd/apps/com.annejan.openttd`. The game looks there first and then in `/sd/openttd`.
- Settings and saved games stay in `/sd/openttd`, which an update does not touch; the app makes the folder
  and the first `openttd.cfg` itself.
- `openttd-card.zip` of the release is the same data for an install by hand.
- Changed settings are kept: the card's file system does not rename over an existing file, which the
  game's way of saving `openttd.cfg` needs.
