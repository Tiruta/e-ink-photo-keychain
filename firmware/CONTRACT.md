# Upload contract (keychain firmware ↔ upload page)

Read on 2026-11-29 from `web/index.html` (the page) and `web-test/mock_server.py` (the mock), as firmware spec C12 and AC-4 require.
Both firmware builds implement exactly this. `firmware/contract_test.py` checks it against any base URL.
The mock's `/__mock/*` control endpoints are **not** part of the contract.
Page spec references: A6 (endpoint and codes), A7 (too-soon exchange), C7 (held response), G4/G7/G8/G9.

Line numbers refer to the files as they were when this was written.

## Endpoint

| Item | Value | Source |
|---|---|---|
| Method and path | `POST /upload` | page `index.html:100` (`"upload": {"path": "/upload"}`), page `index.html:657`; mock `mock_server.py:159` |
| Force query | `force=1`, so the URL becomes `/upload?force=1`. Any other value, or no query, means "not forced" | page `index.html:100` (`"forceQuery": "force=1"`), `index.html:653`; mock `mock_server.py:165` (`parse_qs(...)["force"][0] == "1"`) |
| Request `Content-Type` | `application/octet-stream`. The mock does not check it, so the firmware does not reject other types | page `index.html:658`; mock `mock_server.py:172` (logged only) |
| Request body | exactly **28,800** bytes (240 × 240 × 4 / 8) | page `index.html:90` (panel config); mock `mock_server.py:61` (`FRAME_BYTES`), `mock_server.py:201` |
| Origin | same origin as the page (`/` is served by the device), so no CORS headers | mock `mock_server.py:123-124`; page spec A2 |

## Responses

All bodies are plain text, `Content-Type: text/plain; charset=utf-8`, with a `Content-Length` (mock `mock_server.py:98-107`). The mock also sends `Cache-Control: no-store` on every reply (`mock_server.py:105`), and the firmware does the same.

| Status | Body (exact) | When | Source |
|---|---|---|---|
| `200` | `ok` | Sent only **after the panel refresh has finished**. The response is held open for the whole refresh, about 27 s (G7), or about 54 s with `CLEAR_BEFORE_IMAGE=WHITE` | mock `mock_server.py:214-223` (`time.sleep(delay)` then `reply(200, "ok")`); page `index.html:686` |
| `400` | `bad_size` | Body length ≠ 28,800 | mock `mock_server.py:201-203`; page `index.html:692` |
| `409` | `too_soon <s>` | Not forced, and the last refresh **finished** less than 180 s (G8) ago. `<s>` = whole seconds since it finished, truncated (`int()`), decimal, single space | mock `mock_server.py:208-213`; page `index.html:688` (regex `/too_soon\s+(\d+)/`) |
| `503` | `busy` | A refresh is already running | mock `mock_server.py:205-207`; page `index.html:693` |

Any other status is shown by the page as a generic error with the code (`index.html:695`). A dropped connection after the body was sent is shown as "the keychain restarted" (`index.html:661`, `index.html:685`).

## Order of checks

The mock checks in this order, and the firmware does the same (`mock_server.py:201-214`):

1. Body length ≠ 28,800 → `400 bad_size`. This holds even while a refresh is running.
2. A refresh is running → `503 busy`. This holds even with `force=1`, and even inside the 180 s window.
3. Not forced, and the last refresh ended less than 180 s ago → `409 too_soon <s>`.
4. Otherwise: mark busy, refresh, then record the end time, clear busy, and reply `200 ok`.

A `400`, `409` or `503` does not change the last-refresh time or the busy state.

## Timing

| Item | Value | Source |
|---|---|---|
| Hold before `200` | the refresh duration, G7 = 27 s (`timing.refreshS`) | page `index.html:99`; mock `mock_server.py:64` |
| Minimum interval for `409` | G8 = 180 s (`timing.minIntervalS`), measured from the **end** of the last completed refresh | page `index.html:99`; mock `mock_server.py:65`, `mock_server.py:221` |
| Interval after a cold boot | no record exists, so the first upload never gets `409` | firmware spec C15; mock `mock_server.py:83` (`last_refresh_end = None` at start) |
| Interval scope | one power session only | firmware spec C15, G3 |
| Watchdog | the firmware restarts itself if an upload or refresh has not completed within 300 s (G9) of the upload starting | page `index.html:99` (`watchdogS: 300`); firmware spec G4 |
| Page's give-up time | the page aborts the request at 300 + 30 = 330 s after Send and says the keychain restarted | page `index.html:673` |
| Page messages | "taking longer" after 60 s (`takingLongerAfterS`) | page `index.html:99`, `index.html:674` |

## Not part of the contract

- `/__mock/set`, `/__mock/reset`, `/__mock/log`, `/__mock/last-body`, `/__mock/state` (mock only).
- The mock's `/web-test/` file serving.
- Captive-portal detection URLs. These are firmware behaviour (spec C16) that the page does not use.
