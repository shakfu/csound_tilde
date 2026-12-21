# csnd_code licensing

| Files | License | Origin |
|-|-|-|
| `csnd_code.cpp`, `csnd_syntax.*`, `tests/` | MIT | this repository |
| `vocab/csound_opcodes.inc` | generated | `source/scripts/gen_csound_opcodes.py`, from the vendored Csound 7 |
| `../../thirdparty/mx-code/` | MIT | [mx-code](https://github.com/shakfu/mx-code): editor, Max box, tree-sitter |
| `../../thirdparty/tree-sitter-csound/` | MIT | `grammar.js` from psnd via ssp, relicensed by its sole author; extended here: `../../thirdparty/tree-sitter-csound/README.md` |

The sources are a copy of `csnd_code` in
[mx-code-adapters](https://github.com/shakfu/mx-code-adapters), where adapters
are developed; change them there and copy them back.
