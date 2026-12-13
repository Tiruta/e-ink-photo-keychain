# frames - Tirta's own photo frames

Packed 28,800-byte frames made with the upload page from Tirta's own photos (cat, mycat, me, me2, meme, fren, example, keychain-frame), moved here from `out/` on 2026-12-05 so a test run can't clobber them.

They load as-is on the bench (Pi `showbin`, or `python firmware/contract_test.py <url> --frame frames/<name>.bin`). They are not acceptance data: the firmware ACs use `out/` only.
