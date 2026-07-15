MOBIUS-PRIME N = 100,000,000,000 — NATIVE WINDOWS RUNNER, CORRECTED V2

The previous package stopped after printing its first progress line because Windows PowerShell 5.1 treated normal native stderr output as a terminating error. The mathematical program had not failed. This version fixes the launcher and also sends normal program progress through stdout.

INSTALL OVER THE EXISTING FOLDER

1. Close the old command window.
2. Extract this ZIP over the existing Mobius_100B_Windows_Runner_NATIVE folder.
3. Choose Replace the files in the destination when Windows asks.
4. Double-click START_100B_NATIVE.bat.

Extracting over the existing folder preserves the already downloaded compiler, compiled files, logs, and any verified checkpoint. A fresh extraction also works, but it downloads the portable compiler again.

The corrected launcher:
- does not use WSL;
- requires no administrator access;
- performs a real 100,000-index verified computation test after compilation;
- continues from the embedded verified N=10^10 state or the last completed checkpoint;
- uses all logical CPU threads by default;
- verifies the exact prime-gap/Abel identity every 20,000,000 indices;
- saves a resumable checkpoint after every verified block;
- prevents Windows from sleeping during the run.

To stop safely, close the window or press Ctrl+C. Run START_100B_NATIVE.bat again to resume. Only the unfinished block is repeated.

Completion files:
- mobius_prime_100b_summary.txt
- mobius_prime_100b_run.log
- mobius_prime_100b_summary.sha256.txt

Error details, if any, are recorded in mobius_prime_100b_error.log.
The computation is CPU-intensive. The GPU is not used.

V3 fix
------
This version removes all non-ASCII punctuation from the PowerShell launcher and saves it with a UTF-8 BOM. This prevents Windows PowerShell 5.1 from misreading an em dash as a quote and reporting false syntax errors.

Extract this ZIP into a new empty folder. Do not merge it with an older runner folder.
