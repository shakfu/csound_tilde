# csnd_code licensing

| Files | License | Origin |
|-|-|-|
| `core/` (but `csound_opcodes.inc`), `platform/`, `tests/` (but `syntax_test.cpp`) | MIT | `ck_code` in [chuck-max](https://github.com/shakfu/chuck-max), itself from `py_code` in [shakfu/py](https://github.com/shakfu/py); namespace `ckc` renamed `csc` |
| `csnd_code*.cpp`, `csnd_code.h` | MIT | adapted from `ck_code*.cpp` |
| `csnd_syntax.*`, `tests/syntax_test.cpp` | MIT | this repository |
| `core/csound_opcodes.inc` | generated | `source/scripts/gen_csound_opcodes.py`, from the vendored Csound 7 |
| `thirdparty/tree-sitter/` | MIT | [tree-sitter](https://github.com/tree-sitter/tree-sitter), as vendored by `ck_code` |
| `thirdparty/tree-sitter-csound/` | MIT | `grammar.js` from psnd via ssp, relicensed by its sole author; extended here: `thirdparty/tree-sitter-csound/README.md` |

Changes from `ck_code`:
- Csound keywords and the Csound 7 opcode list in `core/words.cpp`.
- `csound_string` for dropped paths.
- The `class` and `self` color roles are renamed `variable` and `pfield`.
- `.csd`, `.orc`, `.sco`, `.udo` and `.inc` in the save panel.
- Shred tracking is removed.
