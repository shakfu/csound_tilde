# csound~

A Max package with two externals:

- `csound~`: Csound 7 in an MSP object.
- `csnd_code`: a Csound editor box that sends code to `csound~`.

Version 3.0.0 is the Csound 7 release. `ChangeLog` lists every change from the
Csound 6 version.

Tested on macOS 26 with Max 9.2.2. Windows builds are untested.

## Requirements

- Max 9.
- macOS 12 or later. Builds are for the host architecture; `-DBUILD_UNIVERSAL=ON` (untested) adds x86_64.
- To build: Xcode, CMake 3.19+, Python 3.

No Csound install is needed on macOS: `csound~.mxo` embeds the Csound 7.0.0
framework. An installed Csound 6 is neither used nor changed.

## Install

```bash
make setup   # max-sdk-base submodule; links this folder into ~/Documents/Max 9/Packages
make         # builds externals/csound~.mxo and externals/csnd_code.mxo
```

Restart Max after a rebuild. Max keeps an external's code loaded for the whole
session and indexes `externals/` only at launch.

## csound~

```
[csound~ @args "synth.csd -m0" @io 2]
```

The box takes Csound command arguments (`@args`, or a `csound` message) and
the number of signal inlets and outlets. `bang` or `start` compiles and starts
Csound.

### Live mode

Without a csd, orc or sco file, csound~ runs in live mode. The first `orc`,
`score`, `csd`, `evalcode`, `bang` or `start` starts an empty Csound 7 engine
with these defaults:

| Option | Default |
|-|-|
| sample rate | Max's |
| ksmps | 32 |
| nchnls | signal outlets |
| nchnls_i | signal inlets |
| 0dbfs | 1 |

Options in `@args` or a `csound` message override them. Then compile code into
the running engine:

```
orc giRoot = 220
score i1 0 2 1 0.2
evalcode return giRoot * 2     -> evalcode 440. (message outlet)
```

Each message's arguments are joined with spaces into one line of Csound text.
Commas split Max messages, so send code with commas from `csnd_code`.

### Messages

| Message | Arguments | Action |
|-|-|-|
| `bang`, `start` | | compile and start; recompile if running |
| `stop` | | stop performance |
| `reset` | | restart performance |
| `rewind` | | rewind the score |
| `csound` | Csound arguments | set the command line, e.g. `csound -m0 synth.csd` |
| `orc` | code | compile orchestra code into the running engine |
| `csd` | CSD text | compile a CSD into the running engine |
| `score` | score lines | send score events |
| `evalcode` | code | evaluate code; reply `evalcode <value>` |
| `e`, `event` | score line | send one score event, e.g. `e i1 0 1` |
| `c`, `control` | channel, value | set an input channel (number or symbol) |
| `m`, `midi` | MIDI bytes | send MIDI to Csound |
| `int` | byte | send one MIDI byte |
| `loadsamp` | table, channel, file, [offset s], [length s] | read a sound file into a table; a negative table number replaces the table |
| `readbuf` | table, channel, buffer~, [offset], [length] | copy a `buffer~` into a table |
| `writebuf` | table, channel, buffer~, [offset], [length] | copy a table into a `buffer~` |
| `rsidx` | table, index | reply `rsidx <table> <index> <value>` |
| `wsidx` | table, index, value | write a table value |
| `recordstart`, `recordstop` | | record events and MIDI |
| `playstart`, `playstop` | | play the recording |
| `read`, `write` | file (`.xml`, `.json` or binary) | load or save the recording |
| `tempo` | factor | playback speed, 1 = recorded speed |
| `path` | folder | set the current directory |
| `sfdir` | folder | set SFDIR, SSDIR, SADIR, INCDIR |
| `printout` | 0/1 | Csound messages in the Max window |
| `parse` | [`tosub`] | create Max objects from scripting statements in the CSD |
| `run` | command | run a shell command |
| `open` | | open the csd (or orc and sco) in the default editor; also on double-click |
| `restartclocks` | | restart the output clocks |

Offsets and lengths are in seconds. In `readbuf` and `writebuf`, a negative
value counts sample frames.

### Attributes

| Attribute | Default | Meaning |
|-|-|-|
| `@args` | | Csound command arguments |
| `@autostart` | 0 | compile and start on load |
| `@bypass` | 0 | skip Csound; pass inputs to outputs, silence on extra outputs |
| `@io`, `@i`, `@o` | 2 | signal inlets and outlets (box arguments only) |
| `@input` | 1 | accept control messages |
| `@output` | 1 | send output channel values |
| `@interval` | 10 | output clock interval, ms |
| `@overdrive` | 0 | send output values from the audio thread |
| `@matchsr` | 1 | recompile when Csound's sample rate differs from Max's |
| `@message` | 1 | Csound messages in the Max window |
| `@nolatency` | read-only | 1 when ksmps divides Max's vector size |

`@scale`, `@start` and the `noscale` argument are deprecated and print a warning.

### Outlets

From left: one per signal outlet, then:
1. messages: output channels as `<name> <value>`, plus `evalcode` and `rsidx` replies;
2. MIDI bytes;
3. a bang when compilation succeeds;
4. a bang when performance ends.

Channels declared with `chn_k`/`chn_S` in the orchestra are bound to `c`
messages and the message outlet. `invalue`/`outvalue` work for control and
string channels.

## csnd_code

An editor box for Csound code. Its outlet goes to a `csound~` inlet.

| Key | Action |
|-|-|
| Cmd-Shift-Return | send the document, or the selection |
| Cmd-Return | send the block under the caret, or the selection |
| Shift-Return | send the line under the caret, or the selection |
| Return | new line; `endin`, `endif`, `else`, `fi`, `od` line up with their block |
| Tab / Shift-Tab | complete a word, keyword or opcode / outdent |
| Cmd-Z / Cmd-Shift-Z | undo / redo |
| right-click | save, or open a `.csd`, `.orc`, `.sco`, `.udo` or `.inc` file |

Ctrl replaces Cmd on Windows. The messages `eval` and `evalblock` do the same as
Cmd-Shift-Return and Cmd-Return.

What it sends:

| Span | Message |
|-|-|
| document with `<CsoundSynthesizer>` | `csd <text>` |
| any other document, an instr or opcode block, a line of orchestra | `orc <text>` |
| a line in `<CsScore>` | `score <text>` |
| a selection | `score` if it starts in `<CsScore>`, `csd` if it contains `<CsoundSynthesizer>`, else `orc` |

Attributes: `@file`, `@autoload`, `@autowrite`, `@theme` (onedark, catppuccin,
dracula, nord, gruvbox, monokai, solarized), `@fontsize`, `@tabwidth`,
`@linenumbers`, `@titlebar`, `@wrap`, `@matchbrackets`, `@blink`,
`@blinkduration`, `@completion`, `@autoclose`, `@readonly`, `@scrollspeed`, and
one color per role (`@keywordcolor`, `@functioncolor`, `@variablecolor`,
`@pfieldcolor`, ...). The text is saved in the patcher. `@file` is absolute or a
name in the Max search path; when found at load it is read in place of the saved
text.

Highlighting uses a tree-sitter grammar for Csound. Completion offers the
document's words, Csound keywords and the 1494 opcodes of Csound 7.0.0.

## Help

- `help/csound~/csound~.maxhelp`: one tab per topic. The "live coding" tab covers `orc`, `score`, `csd` and `evalcode`.
- `help/csnd_code/csnd_code.maxhelp`: the editor, its keys and attributes.
- `examples/`: patches with their CSDs.

## Build and test

```bash
make          # externals; downloads Csound 7 into vendor/ the first time
make test     # unit tests
make vendor   # only download and stage Csound 7
make clean    # remove build/
```

`source/scripts/vendor_csound7.py` downloads the Csound 7.0.0 macOS release and
checks its SHA-256. It stages `vendor/CsoundLib64.framework` and drops the
plugins that need macOS 26. The build copies the framework into
`csound~.mxo/Contents/Frameworks` and signs the bundle ad hoc.

`make test` runs three suites without Max:

- `csound_tilde_tests`: sequence files (binary, JSON, XML).
- `csound7_tests`: the Csound 7 calls csound~ makes, against the vendored
  framework; every help and example CSD must compile.
- `csnd_code_tests`: highlighting, indentation and eval spans. The editor itself
  is tested in mx-code.

`patchers/tests/` covers what needs Max. Each `test_<suite>.maxpat` runs on
load and writes `PASS`/`FAIL` lines to the Max window and to
`out_<suite>.log` beside it. Open one at a time: `audio`, `sequencer` and
`editor` turn DSP on and off.

| Patch | Checks |
|-|-|
| `test_audio` | signal inlets and outlets, channels, score events, MIDI in and out, bypass, stop |
| `test_tables` | `wsidx`, `rsidx`, `readbuf`, `writebuf`, `loadsamp` (DSP off) |
| `test_sequencer` | record, write and read json, xml and binary, play, `tempo` |
| `test_render` | `-o` render of a csd, read back into a `buffer~` (DSP off) |
| `test_editor` | csnd_code spans into csound~; a checklist for the UI |

After a Csound upgrade, regenerate csnd_code's opcode list:

```bash
python3 source/scripts/gen_csound_opcodes.py
```

Windows: install Csound 7, then configure with
`-DCSOUND_ROOT="C:/Program Files/Csound7_x64"` (the default).

## Layout

```
source/projects/csound_tilde/   csound~ (src/, tests/)
source/projects/csnd_code/      csnd_code (core/, platform/, tests/, thirdparty/)
source/scripts/                 vendor_csound7.py, gen_csound_opcodes.py
help/, examples/                Max help and example patches
patchers/tests/                 Max test patches, cstest.js, fixtures/
vendor/                         Csound 7 framework (generated, ignored by git)
```

## License

- csound~: LGPL-3.0 (`LICENSE.TXT`).
- csnd_code and its tree-sitter grammar: MIT (`source/projects/csnd_code/LICENSE.md`).

## History

- This project was originally created by Matt Ingalls.

- It was later maintained by Davis Pyon.

- Steven Yi updated csound~ to work with Csound 6 and maintained it for a while within the main csound Git repository under the frontends/max\_csound\_tilde folder.

- The project folder and git history were exported (filtered) out and migrated to the current https://github.com/csound/csound_tilde repository.

- This fork converts the project to a Max package, removes obsolete code, and moves it to Csound 7 (3.0.0).
