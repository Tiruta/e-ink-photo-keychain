# status - the Project status page

One job: keep `index.html`, a one-page view of every output (3D models, firmware and software builds, specs), true to what is on disk. It reports; it never changes a spec or a build.

## Inputs
- Reference (every run): `../CONTEXT.md`, section "Status from disk" (where each fact lives)
- Working (this run): the first lines of `../specs/*-SPEC.md`; `../cad/check.md`, `../cad/BUILD-REPORT.md`, `../cad/CONTEXT-openscad.md`; `../out/test-report.json`; `../firmware/check.md`, `../firmware/CONTEXT.md`, `../firmware/esp-idf/BUILD-REPORT.md`; `../assembly/check.md`, `../assembly/BUILD-REPORT.md`, `../assembly/CHANGES.md`; `../_shared/parts.md`; `../bench/`; `../_shared/prototype-plan.md` (Phases section only)
- Working (previews, read by the script): `../cad/module.FCStd`, `../assembly/assembly.FCStd`, `../web/index.html`, `../web-test/fixtures/photos/face.jpg`, `../out/face.png`, `../out/dither-comparison-top-chroma1-bottom-chroma10.png`

Do NOT load: `../_archive/`, `../firmware/*/build/`, source code beyond what the reports say.

## Process
1. Run `python -I _tools/status_previews.py` from the workspace root. Needs FreeCAD 1.1, OpenSCAD and Chrome (paths in the script). It rewrites `img/`.
2. Re-read the inputs and update the facts in `index.html`: versions, dates, verdicts, and any part that moved from "Not started". Flag a build whose spec version is newer than the one it was built from.
3. Local first: the files here are the output. Publish to claude.ai only when Tirta asks; the artifact is a mirror of this folder.

## Outputs
- `index.html` -> `status/`
- `img/*.png` -> `status/img/` (generated, regenerable)

## Check
Tirta reads the page. Published mirror: artifact "Project status", slug `b8707d13-464a-4324-b56a-3e5af7e298b3`, https://claude.ai/artifact/PmyKuugZajMtG6Vk2SXRWa (first published 2026-12-10, private to Tirta). Republish with publish_files to that slug, every file in this folder, only when Tirta asks.
