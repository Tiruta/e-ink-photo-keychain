# specs - one SPEC.md per buildable part

The only files kept across rebuilds (Spec-Driven Prototyping). Each spec carries its own version, Changelog and builder instructions.

| Spec | Builds | Stage contract |
|---|---|---|
| [upload-page-SPEC.md](upload-page-SPEC.md) | `web/`, `web-test/` | [web/CONTEXT.md](../web/CONTEXT.md) |
| [firmware-SPEC.md](firmware-SPEC.md) | `firmware/` | [firmware/CONTEXT.md](../firmware/CONTEXT.md) |
| [module-cad-SPEC.md](module-cad-SPEC.md) | `cad/` (v0.8 waiting for a rebuild: ribbon contact face; `cad/` holds the v0.7 build) | [cad/CONTEXT.md](../cad/CONTEXT.md) |
| [module-cad-openscad-SPEC.md](module-cad-openscad-SPEC.md) | `cad/openscad/` | [cad/CONTEXT-openscad.md](../cad/CONTEXT-openscad.md) |
| [custom-pcb-SPEC.md](custom-pcb-SPEC.md) | `pcb/` (v0.9 Ready for a v1 build, nothing built) | [pcb/CONTEXT.md](../pcb/CONTEXT.md) |
| [module-assembly-SPEC.md](module-assembly-SPEC.md) | `assembly/` (v0.7 Ready for the design build, nothing built) | [assembly/CONTEXT.md](../assembly/CONTEXT.md) |

- To change one: edit it, bump the version, add a Changelog line, then run `python _tools/lint_spec.py specs/<file>`.
- This folder is canonical. Refresh the claude.ai Project mirrors (`claude/*-SPEC.md`) after each bump.
