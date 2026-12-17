# E-Ink Photo Keychain

Battery-free e-ink photo keychain (Waveshare 1.54" Spectra 6 + Seeed XIAO ESP32-C6). Each part is built from a spec in a fresh session; what leaves this folder is `web/index.html`, the firmware image and the module CAD (`cad/module.step`).

Form: an Umbrella of Spec-Driven Prototyping pipelines (spec → build → automated check → bench check) over one shared factory. The pipeline and phase map is in [CONTEXT.md](CONTEXT.md).

## Where things live

| Folder | What it holds | Role |
|---|---|---|
| `specs/` | one SPEC.md per buildable part: the only thing kept across rebuilds | factory |
| `_shared/` | the prototype plan (locked decisions, wiring, risks, phases) and the parts list | factory |
| `waveshare-1in54e/` | panel demo snapshot, datasheet, schematic ([RESOURCES.md](waveshare-1in54e/RESOURCES.md)) | factory, read-only |
| `web/` + `web-test/` | upload page and its tests and mock keychain | stage: upload page |
| `out/` | the upload page's generated frames and reports | stage output, regenerable |
| `firmware/` | keychain firmware builds, upload contract, contract test | stage: firmware |
| `cad/` | FreeCAD model of the display module (panel + driver board) and its STEP; the XIAO vendor STEP | stage: module CAD |
| `assembly/` | both boards plus the 3D-printed enclosure, in FreeCAD (case v1 built from spec v0.7; case v2, a fork for the custom PCB: spec v0.3 Ready) | stage: assembly |
| `pcb/` | the custom PCB: raw panel + Espressif module on one board (spec v0.10; built from v0.9 on 2026-12-16, rebuild due for the Ø2.70 holes) | stage: custom PCB |
| `bench/` | on-device results and hardware evidence (palette RAWs) | stage: bench |
| `frames/` | Tirta's own photo frames, ready to send | product, kept |
| `status/` | the Project status page and its preview images | report, regenerable |
| `_tools/` | `lint_spec.py` (specs), `links.py` (links and input paths), `status_previews.py` (status page images) | workspace |
| `_archive/` | superseded material, never loaded | workspace |

## Route by task

| If you are asked to | Read | Then stop at |
|---|---|---|
| build or rebuild the upload page | [web/CONTEXT.md](web/CONTEXT.md) | its check |
| build or rebuild a firmware | [firmware/CONTEXT.md](firmware/CONTEXT.md) | its check |
| build or rebuild the display module CAD | [cad/CONTEXT.md](cad/CONTEXT.md) | its check |
| continue the assembly or enclosure: answer its open questions, or build it | [assembly/CONTEXT.md](assembly/CONTEXT.md) | Tirta's answers, then its check |
| continue the custom PCB: answer its open questions, or build it | [pcb/CONTEXT.md](pcb/CONTEXT.md) | Tirta's answers, then its check |
| add, swap or look up a physical part | [_shared/parts.md](_shared/parts.md) | — |
| run or record a hardware test | [bench/CONTEXT.md](bench/CONTEXT.md) | Tirta's verdict |
| change a requirement or fix a build problem | the spec in `specs/`, per its process note | a version bump + Changelog line |
| look up wiring, decisions or risks | [_shared/prototype-plan.md](_shared/prototype-plan.md) | — |
| report status | [CONTEXT.md](CONTEXT.md), "Status from disk" | report what exists |
| refresh the Project status page | [status/CONTEXT.md](status/CONTEXT.md) | Tirta's read; publish only when asked |

## The rules

1. A build never patches its own output: fix the spec, bump its version, rebuild from scratch. One approved exception: the assembly's design build ([assembly/CONTEXT.md](assembly/CONTEXT.md)).
2. Load only what the stage contract lists. Never load `_archive/` or `firmware/arduino/build/`.
3. `specs/` on disk is canonical. The claude.ai Project copies are mirrors, refreshed after each bump.
4. Nothing moves to the next stage until the last one's check passes.
