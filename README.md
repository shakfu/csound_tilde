# csound~

A Max/MSP external for Csound.

## History

- This project was originally created by Matt Ingalls. 

- It was later maintained by Davis Pyon.  

- Steven Yi updated csound~ to work with Csound 6 and maintained it for a while within the main csound Git repository under the frontends/max\_csound\_tilde folder.

- The project folder and git history were exported (filtered) out and migrated to the current https://github.com/csound/csound_tilde repository.  

- This fork has the objective of converting the project to a Max Package structure, removing deprecated or obsolete code, and improving the build options for both macOS and Windows.


## Csound 7

This branch builds csound~ against Csound 7. It also adds `csnd_code`, a
Csound editor box. See `ChangeLog` (v2.0.0).

Tested on macOS only. Max is needed to run the externals; `make test` runs without it.

## Build (macOS)

Requires Xcode, CMake 3.19+ and Python 3. Deployment target: macOS 12.

```bash
make setup   # first time: max-sdk-base submodule, link into Max 9 Packages
make         # externals/csound~.mxo and externals/csnd_code.mxo
make test    # unit tests
```

`make` runs `source/scripts/vendor_csound7.py` once. The script downloads the
Csound 7.0.0 macOS release, checks its SHA-256 and stages the framework in
`vendor/`. The build embeds the framework in `csound~.mxo`, so a Csound
install is not needed. It also leaves any Csound 6 install untouched.

After a Csound upgrade, regenerate csnd_code's opcode list:

```bash
python3 source/scripts/gen_csound_opcodes.py
```

## Build (Windows)

Untested. Install Csound 7, then configure with
`-DCSOUND_ROOT="C:/Program Files/Csound7_x64"` (the default).

## Objects

- `csound~`: Csound 7 in an MSP object. See `help/csound~/csound~.maxhelp`. The
  "live coding" tab covers the `orc`, `score`, `csd` and `evalcode` messages.

- `csnd_code`: an editor box. It sends `orc`, `score` or `csd` to csound~. See
  `help/csnd_code/csnd_code.maxhelp`.
