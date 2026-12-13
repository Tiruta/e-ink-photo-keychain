# web - stage 1: build the upload page

One job: build `web/index.html`, its tests and the mock keychain from the page spec, and prove them with the automated ACs.

## Inputs
- Reference (every run): `../specs/upload-page-SPEC.md` (the whole job: constraints, Givens, ACs, §7 builder instructions)
- Reference (every run): `../web-test/fixtures/photos/SOURCES.md` (the acceptance photos and their licences)

Do NOT load: `../firmware/`, `../waveshare-1in54e/` (the page spec's Givens already carry the panel facts it needs), `../bench/`, `../_archive/`. Do not open `../out/` as an input: it is this stage's output.

## Process
1. If the spec is missing, stop and say so. Follow the spec's §7 exactly; this contract adds only where files go and how the check is recorded.
2. Write the C10 layout: `web/index.html` (shipped), `web-test/` (tests, mock, `README.md` run guide), `web-test/fixtures/`.
3. Run `python web-test/run_tests.py`. With `--bench` it also writes the AC-13 timings.
4. A failing AC after 3 attempts: stop and report. The fix goes into the spec, not into the code.

## Outputs
- `index.html` -> `web/` (the only file shipped to the keychain)
- tests and mock -> `../web-test/`
- frames, previews, reports -> `../out/` (see [out/CONTEXT.md](../out/CONTEXT.md))

## Check
`run_tests.py` is the check: exit code 0 = every automated AC passed. Record it as `out/check.md`, first line `pass` or `fail: <AC ids>`, from `out/test-report.json`. The needs-device ACs (AC-4, AC-11, real-keychain AC-13) go to `bench/`.
