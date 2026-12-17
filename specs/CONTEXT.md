# specs - one SPEC.md per buildable part

The only files kept across rebuilds (Spec-Driven Prototyping). Each spec carries its own version, Changelog and builder instructions.

| Spec | Builds | Stage contract |
|---|---|---|
| [upload-page-SPEC.md](upload-page-SPEC.md) | `web/`, `web-test/` | [web/CONTEXT.md](../web/CONTEXT.md) |
| [firmware-SPEC.md](firmware-SPEC.md) | `firmware/` | [firmware/CONTEXT.md](../firmware/CONTEXT.md) |
| [module-cad-SPEC.md](module-cad-SPEC.md) | `cad/` (v0.8 waiting for a rebuild: ribbon contact face; `cad/` holds the v0.7 build) | [cad/CONTEXT.md](../cad/CONTEXT.md) |
| [module-cad-openscad-SPEC.md](module-cad-openscad-SPEC.md) | `cad/openscad/` | [cad/CONTEXT-openscad.md](../cad/CONTEXT-openscad.md) |
| [custom-pcb-SPEC.md](custom-pcb-SPEC.md) | `pcb/` (v0.10; the build in `pcb/` is from v0.9, so a rebuild is due for the Ø2.70 holes) | [pcb/CONTEXT.md](../pcb/CONTEXT.md) |
| [module-assembly-SPEC.md](module-assembly-SPEC.md) | `assembly/` (case v1, v0.7, design build done 2026-12-15) | [assembly/CONTEXT.md](../assembly/CONTEXT.md) |
| [case-v2-SPEC.md](case-v2-SPEC.md) | `assembly/v2/` (case v2, a fork for the custom PCB; v0.3 Ready, nothing built) | [assembly/CONTEXT.md](../assembly/CONTEXT.md) |

- To change one: edit it, bump the version, add a Changelog line, then run `python _tools/lint_spec.py specs/<file>`.
- This folder is canonical. Refresh the claude.ai Project mirrors (`claude/*-SPEC.md`) after each bump.
