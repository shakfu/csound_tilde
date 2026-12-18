# TODO

## Known issues in 3.0.0

- **Every start sends a done bang.** `Compile()` calls `Stop()`, which bangs
  the done outlet before the compiled outlet. A patch that reacts to "done"
  also fires on each `start`, `reset` or `bang`.
- **`<CsOptions>` is not scanned.** `-o file.wav` in a csd's options does not
  switch csound~ to rendering; only the `csound` message's arguments do.
- **`loadsamp` has no frame units.** Its offset and length are always
  seconds. `readbuf` and `writebuf` treat negative values as frames.
- **Windows is unbuilt.** CMake has a Windows path (`CSOUND_ROOT`), but
  no build has run against Csound 7.
- **Universal (x86_64) build untested.**
- **No CI.** The Azure config was removed with the Csound 6 scripts.

## Untested in Max

- The manual checklist in `patchers/tests/test_editor.maxpat` (colors,
  completion, indent, brackets, undo, save/open, theme).
- `parse` and `parse tosub` (scripting statements in a CSD).
- `open` and double-click (open the CSD in an editor).
- `run` (shell command).
- `@overdrive 1`, `@interval`, `@input 0`, `@output 0`, `@autostart 1`.
- `rewind` and `reset` on a CSD with a score.

## Upstream issues (csound/csound_tilde)

Open issues on <https://github.com/csound/csound_tilde/issues>, checked
against 3.0.0. "Unverified" means the code changed but no test covers the
report.

| Issue | Report | Status in 3.0.0 |
|-|-|-|
| [#2](https://github.com/csound/csound_tilde/issues/2) | CSD paths corrupted: "UnifiedCSD", "Could not convert ... to FSRef" | Unverified. The FSRef code is commented out (`util.cpp:178`). Path conversion remains in `convertMaxPathToPosixPath`. Add a test with spaces and non-ASCII in the path. |
| [#5](https://github.com/csound/csound_tilde/issues/5) | `dlopen` fails: binary linked to a builder's local `CsoundLib64.framework` | Fixed. The framework is embedded in `csound~.mxo` and found by rpath. |
| [#9](https://github.com/csound/csound_tilde/issues/9) | `strget` sometimes reports a wrong string | Unverified. String channels were rewritten to Csound 7's `STRINGDAT`. Run the issue's patch over time. |
| [#10](https://github.com/csound/csound_tilde/issues/10) | Distribute as a Max package, installable from the Package Manager | Partial. The repo has a package layout (`externals/`, `help/`, `patchers/`, `examples/`). Missing: `package-info.json`, a release archive, a Package Manager submission. |
| [#11](https://github.com/csound/csound_tilde/issues/11) | `loscil` will not play a table filled by `readbuf` | Likely open. `readbuf` creates tables with GEN07 (`CsoundTable.cpp`). GEN07 tables carry no sample rate or base pitch, which `loscil` reads from GEN01 tables. This cause is inferred, not tested. Fix: create the table with GEN01 semantics, or document `loscil` with an explicit `ibas`. |
| [#12](https://github.com/csound/csound_tilde/issues/12) | `readbuf` copies one channel of a stereo `buffer~` | Likely open. Channel 0 now copies all channels interleaved, but the GEN07 table still reports 1 channel, so stereo `loscil` reads it as mono. Same fix as #11. |
| [#14](https://github.com/csound/csound_tilde/issues/14) | README with status and install instructions | Fixed. `README.md` was rewritten for 3.0.0. |
| [#15](https://github.com/csound/csound_tilde/issues/15) | Fork announcement: macOS fixes, relocatable build | Done in this fork. Post a follow-up comment linking the 3.0.0 tag. |
