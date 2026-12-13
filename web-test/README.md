# web-test: tests and mock keychain for `web/index.html`

Everything here runs on the PC only and is never shipped. Python 3 standard library only, no installs.
Run the commands from the project root.

| Command | What it does |
|---|---|
| `python web-test/run_tests.py` | Starts the mock and headless Chrome, runs every automated AC, prints pass/fail with evidence. Writes `out/test-report.json`, `out/network-log.txt`, and a `.bin` + `.png` per reference photo. Exit code 1 if anything fails. |
| `python web-test/run_tests.py --bench` | AC-13 timings with 6× CPU throttling. Writes `out/ac13-timings.json`. Takes about 40 s because the mock holds the upload for G7 (27 s). |
| `python web-test/mock_server.py` | Mock keychain on http://127.0.0.1:8800/. Open `/` for the page, or `/web-test/test.html` to run the tests by hand in any browser. Use `--delay 5` for a shorter hold, and `--host 0.0.0.0` to open it from a phone on the same WiFi. |
| `python web-test/make_fixtures.py` | Regenerates the synthetic images in `fixtures/` from the config table in `web/index.html`. |

The page can also be opened straight from disk (`web/index.html`) to pick photos, crop, adjust and download the `.bin` and `.png`. Sending needs the mock or the real keychain.

The reference photos and their licences are in `fixtures/photos/SOURCES.md`.
