# Downward Expander (Windows x64 VST3)

Mono or stereo, with an optional external sidechain. Built with JUCE 9.0.7.

## Option A: let GitHub build it (nothing to install)
1. Create a repository on GitHub and upload the contents of this folder,
   including the `.github` folder.
2. Open the Actions tab and wait for "Build Windows VST3" to finish.
3. Download `DownwardExpander-Windows-x64` and unzip it.

## Option B: build on your PC
1. Install Git and Visual Studio (Community is free) with the
   "Desktop development with C++" workload.
2. Open "Developer Command Prompt for VS", go to this folder, run
   `build_windows.bat`. The first run downloads JUCE.

## Install
Copy the whole `Downward Expander.vst3` folder to
`C:\Program Files\Common Files\VST3\` and rescan plugins in your DAW.

## Using the sidechain
1. In your DAW, route the trigger track to the plugin's sidechain input.
2. Switch on "External sidechain" in the plugin window.

The level of the sidechain signal then controls how much the main signal is
turned down. SC HPF filters the trigger only. With the switch off, or with the
sidechain input disabled, the plugin follows the main input. If the switch is on
and the input is enabled but silent, the signal is reduced by up to the Range value.

## Controls
| Control | Range | Default |
|---|---|---|
| Threshold | -80 to 0 dB | -40 |
| Ratio | 1:1 to 20:1 | 2:1 |
| Knee | 0 to 24 dB | 6 |
| Range (maximum reduction) | 0 to 80 dB | 40 |
| Attack (opening) | 0.1 to 100 ms | 2 |
| Hold | 0 to 500 ms | 20 |
| Release (closing) | 5 to 2000 ms | 150 |
| SC HPF (20 Hz = off) | 20 to 2000 Hz | 20 |
| Makeup | 0 to 24 dB | 0 |

## Licence
JUCE is dual-licensed (AGPLv3 or a JUCE licence). Check which applies before
distributing the plugin, especially if it is closed source.
