# M3 WAV effects

The Windows application loads optional numbered WAVs from its own data_files
directory. CMake copies the files it finds in SC2K_DEMO_DIR at configure
time, in both builds. The supplied demo has six files.

| File | Trigger | Reference in simdemo.exe |
| --- | --- | --- |
| 500.WAV | Roads, rail, subway, tunnel, link, pipes, plants, water facilities and port zoning | 00432A85 |
| 501.WAV | Failed placement, insufficient tree or water funds, invalid dispatch target, missing team selection | 00432A85, 00435900, 00442103, 004422E4, 004424C6, 0046CAB0 |
| 504.WAV | Animated removal, aircraft explosion, earthquake and volcano | 0044A2B1, 00446433, 0044FA2C, 0044F1C7 |
| 505.WAV | Dialog child press except edit fields, centering and manual incident navigation | 00470CC8, 00432A85, 00407EAD |
| 508.WAV | Continuous clear, level, raise, lower and dezone while captured | 00436218, 00435EC5, 00436CEC, 00436E2E, 00437BC7 |
| 514.WAV | Power line, monster attack and microwave incident | 00432A85, 004465CA, 00450413 |

The custom tool palette also uses 505 to approximate the original button
feedback. Automatic incident centering leaves the disaster sound playing.
Simulation callbacks forward typed removal, ship and terminal requests.
Emergency frames reuse the scan's existing random draws. Adjacent identical
requests collapse to one sound per burst. A manual demolition publishes the
removal cue only after the edit succeeds.

## Playback and limits

0046FA17 loads numbered files. 0046FB3A plays one asynchronous WinMM
memory sound at a time. The reconstruction keeps validated 11025 Hz mono
8-bit PCM buffers alive until playback stops. It suppresses a repeated
request for the duration of that sample. The frame timer resumes an
interrupted 508 while the gesture is still active. Capture loss, mute,
minimizing and exit end the loop. Music has independent controls.

The original duration table and its heartbeat counter are approximated
with sample lengths and elapsed milliseconds. The desktop dialog filter
uses mouse messages on direct child controls. The reconstruction does
not reproduce every original window class or every animation frame.
Requests for absent files, including ordinary RCI zoning and tree planting
(503), water (511), advisor feedback (512) and emergency units (506, 509,
525), stay silent. The demo also lacks the extended disaster ambience and
siren loops. No system beep or replacement recording is used.

## Checks

- SoundEffects uses the demo samples and a recording output to check
  replacement, repeat suppression, interrupted loops, capture release,
  missing paths, reload and device failure.
- CommandRouting uses a silent output in the MFC process and the copied
  runtime assets. It exercises independent toggles, child control clicks,
  edit field exclusion and a refused coal plant.
- Placement checks removal of a stadium. DisasterEffects checks earthquake,
  volcano, microwave and the first aircraft explosion frame alongside
  the existing deterministic state and random stream assertions.

The user confirmed audible effects and music and signed off on M3.
For a repeatable listening check, enable Sound Effects, place a road and a
power line, then hold the terrain tool and release it. Check that the
loop stops on release, and that turning off effects leaves MIDI playing.
The automated checks do not establish audible output on a real device.
