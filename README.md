# E-Ink Photo Keychain

A battery-free e-ink photo keychain: a Waveshare 1.54" Spectra 6 (E) panel and a Seeed XIAO ESP32-C6. The recipient plugs it into USB-C, joins its WiFi and uploads a photo from a web page. No app needed.

Start at [AGENTS.md](AGENTS.md) for where everything lives (people and AI sessions both). The pipeline and status are in [CONTEXT.md](CONTEXT.md), and decisions and wiring in [_shared/prototype-plan.md](_shared/prototype-plan.md).

## Building a part

Open a fresh AI session in this folder and paste:

> Read AGENTS.md, then the stage contract for <the upload page | the firmware (Arduino | ESP-IDF)>, then its spec in full. Do not build yet. List only the questions the spec does not answer, then wait. After "go", follow the spec's §7 exactly.

Problems found in a build go back into the spec (bump the version and add a Changelog line), then rebuild from scratch.
