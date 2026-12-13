# _shared - the factory every stage reads

Stable facts that hold across runs. Stage contracts point at the exact file they need; nothing loads this folder whole.

| File | Holds | Read by |
|---|---|---|
| [prototype-plan.md](prototype-plan.md) | locked decisions, XIAO and Pi wiring, open risks, phases 1–6 | `bench/`, spec authoring |
| [parts.md](parts.md) | the physical items in the unit: in hand, chosen, candidate or open | `assembly/`, spec authoring |

The other factory pieces have homes of their own: the specs are in `../specs/`, and the panel vendor material is in `../waveshare-1in54e/`. The build scripts hard-code that path, so it stays at the root.
