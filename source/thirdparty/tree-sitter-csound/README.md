# tree-sitter-csound (vendored)

The Csound grammar for `csnd_code`. `grammar.js` comes from
`~/projects/personal/ssp/external/tree-sitter-csound`, which took it from
[psnd](https://github.com/shakfu/psnd) at `bbf5f236`. This copy is MIT (`LICENSE`); its
author wrote the psnd and ssp copies alone.

It is a token grammar. `source_file` is a flat token sequence, so the tree has no
`instr` blocks. `csnd_syntax.cpp` derives blocks and CSD sections from the tokens.

Changes from ssp's copy:

- `//` line comments.
- String escapes as `escape_sequence` children of `string`. ssp's `/"[^"]*"/` ended a string at `\"`.
- `{{ ... }}` strings (`brace_string`).
- Preprocessor directives (`preproc`) and macro uses (`macro`).
- Brackets split from `operator` into `bracket`.
- `variable` allows a digit after the type letter (`a1`, `S1`), plus the `S`, `b` and `B` types.
- `struct`, `endstruct`, compound assignment operators, hex and leading-dot numbers.
- `\r` is whitespace.

`src/` is generated with tree-sitter-cli 0.27.2 (language ABI 15). To change it,
edit `grammar.js`, run `tree-sitter generate --abi 15` here, then run `make test`
from the repository root. `queries/highlights.scm` is kept for editors only.
`csnd_syntax.cpp` maps node types to roles directly.
