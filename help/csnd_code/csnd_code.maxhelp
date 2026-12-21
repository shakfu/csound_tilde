{
    "patcher": {
        "fileversion": 1,
        "appversion": {
            "major": 9,
            "minor": 2,
            "revision": 2,
            "architecture": "x64",
            "modernui": 1
        },
        "classnamespace": "box",
        "rect": [ 100.0, 100.0, 960.0, 676.0 ],
        "showrootpatcherontab": 0,
        "showontab": 0,
        "boxes": [
            {
                "box": {
                    "id": "tab-basic",
                    "maxclass": "newobj",
                    "numinlets": 0,
                    "numoutlets": 0,
                    "patcher": {
                        "fileversion": 1,
                        "appversion": {
                            "major": 9,
                            "minor": 2,
                            "revision": 2,
                            "architecture": "x64",
                            "modernui": 1
                        },
                        "classnamespace": "box",
                        "rect": [ 100.0, 126.0, 960.0, 650.0 ],
                        "showontab": 1,
                        "boxes": [
                            {
                                "box": {
                                    "fontface": 1,
                                    "fontsize": 16.0,
                                    "id": "title",
                                    "maxclass": "comment",
                                    "numinlets": 1,
                                    "numoutlets": 0,
                                    "patching_rect": [ 20.0, 15.0, 504.0, 24.0 ],
                                    "text": "csnd_code : a Csound editor box for csound~"
                                }
                            },
                            {
                                "box": {
                                    "id": "desc",
                                    "linecount": 3,
                                    "maxclass": "comment",
                                    "numinlets": 1,
                                    "numoutlets": 0,
                                    "patching_rect": [ 20.0, 45.0, 504.0, 47.0 ],
                                    "text": "Turn on audio, click into the editor and press Cmd-Shift-Return. csnd_code sends\n'orc <code>', 'score <code>' or 'csd <code>' to csound~. A csound~ with no csd, orc\nor sco argument starts an empty Csound 7 engine for them. Errors go to the Max window."
                                }
                            },
                            {
                                "box": {
                                    "fontface": 1,
                                    "id": "msgs-h",
                                    "maxclass": "comment",
                                    "numinlets": 1,
                                    "numoutlets": 0,
                                    "patching_rect": [ 160.0, 106.0, 203.0, 20.0 ],
                                    "text": "The same actions as messages"
                                }
                            },
                            {
                                "box": {
                                    "id": "m-eval",
                                    "maxclass": "message",
                                    "numinlets": 2,
                                    "numoutlets": 1,
                                    "outlettype": [ "" ],
                                    "patching_rect": [ 25.0, 105.0, 40.0, 22.0 ],
                                    "text": "eval"
                                }
                            },
                            {
                                "box": {
                                    "id": "m-block",
                                    "maxclass": "message",
                                    "numinlets": 2,
                                    "numoutlets": 1,
                                    "outlettype": [ "" ],
                                    "patching_rect": [ 70.0, 105.0, 70.0, 22.0 ],
                                    "text": "evalblock"
                                }
                            },
                            {
                                "box": {
                                    "csnd_code_caret": 0,
                                    "csnd_code_scroll": 0.0,
                                    "csnd_code_text": "<CsoundSynthesizer>\n<CsInstruments>\n; Cmd-Return in an instr sends the block as `orc`.\n; Cmd-Shift-Return sends the whole document as `csd`.\n\ninstr 1\n  kenv madsr 0.01, 0.1, 0.6, 0.3\n  aosc vco2 p5 * kenv, p4\n  aflt moogladder aosc, 400 + 3000 * kenv, 0.4\n  outs aflt, aflt\nendin\n\ninstr 2\n  ; an arpeggio, scheduled from the orchestra\n  inotes[] fillarray 60, 63, 67, 70, 72\n  icnt = 0\n  while icnt < lenarray(inotes) do\n    schedule 1, icnt * 0.15, 0.3, mtof:i(inotes[icnt]), 0.2\n    icnt += 1\n  od\nendin\n</CsInstruments>\n<CsScore>\n; Shift-Return on a score line sends it as `score`.\ni1 0 1 220 0.3\ni2 1 1\n</CsScore>\n</CsoundSynthesizer>\n",
                                    "file": "",
                                    "id": "ed",
                                    "maxclass": "csnd_code",
                                    "numinlets": 1,
                                    "numoutlets": 1,
                                    "outlettype": [ "" ],
                                    "patching_rect": [ 25.0, 150.0, 520.0, 380.0 ]
                                }
                            },
                            {
                                "box": {
                                    "fontface": 1,
                                    "id": "keys-h",
                                    "maxclass": "comment",
                                    "numinlets": 1,
                                    "numoutlets": 0,
                                    "patching_rect": [ 560.0, 150.0, 380.0, 20.0 ],
                                    "text": "Keys (click into the editor first)"
                                }
                            },
                            {
                                "box": {
                                    "id": "keys",
                                    "linecount": 13,
                                    "maxclass": "comment",
                                    "numinlets": 1,
                                    "numoutlets": 0,
                                    "patching_rect": [ 560.0, 172.0, 380.0, 181.0 ],
                                    "text": "Cmd-Shift-Return: send the document. A document with\n<CsoundSynthesizer> goes out as 'csd', anything else as 'orc'.\n\nCmd-Return: send the instr or opcode block under the caret as 'orc',\na score line as 'score', else the line as 'orc'.\n\nShift-Return: send the line under the caret, as 'score' in <CsScore>,\nelse as 'orc'.\n\nWith a selection, each sends only the selection.\n\nReturn: new line. endin, endif, else, fi and od line up with their block.\n\nTab: complete a word, keyword or opcode. Shift-Tab: outdent.\n\nCmd-Z / Cmd-Shift-Z: undo / redo. Ctrl for Cmd on Windows.\n\nRight-click: save, or open a .csd, .orc, .sco or .udo file."
                                }
                            },
                            {
                                "box": {
                                    "id": "cs",
                                    "maxclass": "newobj",
                                    "numinlets": 2,
                                    "numoutlets": 6,
                                    "outlettype": [ "signal", "signal", "list", "int", "bang", "bang" ],
                                    "patching_rect": [ 25.0, 550.0, 120.0, 22.0 ],
                                    "saved_object_attributes": {
                                        "args": "",
                                        "autostart": 0,
                                        "bypass": 0,
                                        "input": 1,
                                        "interval": 10,
                                        "matchsr": 1,
                                        "message": 1,
                                        "output": 1,
                                        "overdrive": 0
                                    },
                                    "text": "csound~"
                                }
                            },
                            {
                                "box": {
                                    "id": "dac",
                                    "maxclass": "ezdac~",
                                    "numinlets": 2,
                                    "numoutlets": 0,
                                    "patching_rect": [ 25.0, 585.0, 45.0, 45.0 ]
                                }
                            },
                            {
                                "box": {
                                    "id": "dac-c",
                                    "maxclass": "comment",
                                    "numinlets": 1,
                                    "numoutlets": 0,
                                    "patching_rect": [ 77.0, 597.0, 80.0, 20.0 ],
                                    "text": "audio on/off"
                                }
                            },
                            {
                                "box": {
                                    "id": "cs-c",
                                    "maxclass": "comment",
                                    "numinlets": 1,
                                    "numoutlets": 0,
                                    "patching_rect": [ 160.0, 550.0, 600.0, 20.0 ],
                                    "text": "csound~ in live mode: Max's sample rate, ksmps 32, nchnls 2, 0dbfs 1."
                                }
                            }
                        ],
                        "lines": [
                            {
                                "patchline": {
                                    "destination": [ "dac", 1 ],
                                    "source": [ "cs", 1 ]
                                }
                            },
                            {
                                "patchline": {
                                    "destination": [ "dac", 0 ],
                                    "source": [ "cs", 0 ]
                                }
                            },
                            {
                                "patchline": {
                                    "destination": [ "cs", 0 ],
                                    "source": [ "ed", 0 ]
                                }
                            },
                            {
                                "patchline": {
                                    "destination": [ "ed", 0 ],
                                    "source": [ "m-block", 0 ]
                                }
                            },
                            {
                                "patchline": {
                                    "destination": [ "ed", 0 ],
                                    "source": [ "m-eval", 0 ]
                                }
                            }
                        ]
                    },
                    "patching_rect": [ 20.0, 20.0, 120.0, 22.0 ],
                    "text": "p basic"
                }
            },
            {
                "box": {
                    "id": "tab-attributes",
                    "maxclass": "newobj",
                    "numinlets": 0,
                    "numoutlets": 0,
                    "patcher": {
                        "fileversion": 1,
                        "appversion": {
                            "major": 9,
                            "minor": 2,
                            "revision": 2,
                            "architecture": "x64",
                            "modernui": 1
                        },
                        "classnamespace": "box",
                        "rect": [ 0.0, 26.0, 960.0, 650.0 ],
                        "showontab": 1,
                        "boxes": [
                            {
                                "box": {
                                    "id": "desc",
                                    "linecount": 2,
                                    "maxclass": "comment",
                                    "numinlets": 1,
                                    "numoutlets": 0,
                                    "patching_rect": [ 20.0, 15.0, 860.0, 33.0 ],
                                    "text": "Attributes are set from the inspector or with messages. Colors follow @theme unless set\none by one (@bgcolor, @keywordcolor, ...). 'themes' prints the theme names."
                                }
                            },
                            {
                                "box": {
                                    "id": "am0",
                                    "maxclass": "message",
                                    "numinlets": 2,
                                    "numoutlets": 1,
                                    "outlettype": [ "" ],
                                    "patching_rect": [ 20.0, 60.0, 110.0, 22.0 ],
                                    "text": "themes"
                                }
                            },
                            {
                                "box": {
                                    "id": "am1",
                                    "maxclass": "message",
                                    "numinlets": 2,
                                    "numoutlets": 1,
                                    "outlettype": [ "" ],
                                    "patching_rect": [ 140.0, 60.0, 110.0, 22.0 ],
                                    "text": "theme dracula"
                                }
                            },
                            {
                                "box": {
                                    "id": "am2",
                                    "maxclass": "message",
                                    "numinlets": 2,
                                    "numoutlets": 1,
                                    "outlettype": [ "" ],
                                    "patching_rect": [ 20.0, 90.0, 110.0, 22.0 ],
                                    "text": "theme onedark"
                                }
                            },
                            {
                                "box": {
                                    "id": "am3",
                                    "maxclass": "message",
                                    "numinlets": 2,
                                    "numoutlets": 1,
                                    "outlettype": [ "" ],
                                    "patching_rect": [ 140.0, 90.0, 110.0, 22.0 ],
                                    "text": "fontsize 15"
                                }
                            },
                            {
                                "box": {
                                    "id": "am4",
                                    "maxclass": "message",
                                    "numinlets": 2,
                                    "numoutlets": 1,
                                    "outlettype": [ "" ],
                                    "patching_rect": [ 20.0, 120.0, 110.0, 22.0 ],
                                    "text": "fontsize 12"
                                }
                            },
                            {
                                "box": {
                                    "id": "am5",
                                    "maxclass": "message",
                                    "numinlets": 2,
                                    "numoutlets": 1,
                                    "outlettype": [ "" ],
                                    "patching_rect": [ 140.0, 120.0, 110.0, 22.0 ],
                                    "text": "linenumbers 0"
                                }
                            },
                            {
                                "box": {
                                    "id": "am6",
                                    "maxclass": "message",
                                    "numinlets": 2,
                                    "numoutlets": 1,
                                    "outlettype": [ "" ],
                                    "patching_rect": [ 20.0, 150.0, 110.0, 22.0 ],
                                    "text": "linenumbers 1"
                                }
                            },
                            {
                                "box": {
                                    "id": "am7",
                                    "maxclass": "message",
                                    "numinlets": 2,
                                    "numoutlets": 1,
                                    "outlettype": [ "" ],
                                    "patching_rect": [ 140.0, 150.0, 110.0, 22.0 ],
                                    "text": "wrap 0"
                                }
                            },
                            {
                                "box": {
                                    "id": "am8",
                                    "maxclass": "message",
                                    "numinlets": 2,
                                    "numoutlets": 1,
                                    "outlettype": [ "" ],
                                    "patching_rect": [ 20.0, 180.0, 110.0, 22.0 ],
                                    "text": "wrap 1"
                                }
                            },
                            {
                                "box": {
                                    "id": "am9",
                                    "maxclass": "message",
                                    "numinlets": 2,
                                    "numoutlets": 1,
                                    "outlettype": [ "" ],
                                    "patching_rect": [ 140.0, 180.0, 110.0, 22.0 ],
                                    "text": "readonly 1"
                                }
                            },
                            {
                                "box": {
                                    "id": "am10",
                                    "maxclass": "message",
                                    "numinlets": 2,
                                    "numoutlets": 1,
                                    "outlettype": [ "" ],
                                    "patching_rect": [ 20.0, 210.0, 110.0, 22.0 ],
                                    "text": "readonly 0"
                                }
                            },
                            {
                                "box": {
                                    "csnd_code_caret": 0,
                                    "csnd_code_scroll": 0.0,
                                    "csnd_code_text": "; a box for trying attributes\ninstr 1\n  a1 oscili 0.2, 440\n  outs a1, a1\nendin\n",
                                    "file": "",
                                    "id": "ed",
                                    "maxclass": "csnd_code",
                                    "numinlets": 1,
                                    "numoutlets": 1,
                                    "outlettype": [ "" ],
                                    "patching_rect": [ 270.0, 60.0, 610.0, 240.0 ]
                                }
                            },
                            {
                                "box": {
                                    "id": "list",
                                    "linecount": 13,
                                    "maxclass": "comment",
                                    "numinlets": 1,
                                    "numoutlets": 0,
                                    "patching_rect": [ 20.0, 320.0, 520.0, 181.0 ],
                                    "text": "@file  path of a .csd, .orc, .sco or .udo file; read on load when @autoload is on\n@autoload (1)  read @file when it is set\n@autowrite (0)  write @file 400 ms after each edit\n@theme  onedark catppuccin dracula nord gruvbox monokai solarized\n@fontsize (12)  @tabwidth (4)  @scrollspeed (3)\n@linenumbers (1)  @titlebar (1)  @wrap (1)  @matchbrackets (1)\n@blink (1)  @blinkduration (500)  flash the code that was sent, in ms\n@completion (1)  Tab completes words, keywords and Csound 7 opcodes\n@autoclose (1)  type the closing bracket or quote\n@readonly (0)  no edits; sending still works\nColors: @bgcolor @textcolor @keywordcolor @functioncolor @variablecolor\n@pfieldcolor @builtincolor @directivecolor @stringcolor @commentcolor ...\nThe text is saved in the patcher."
                                }
                            }
                        ],
                        "lines": [
                            {
                                "patchline": {
                                    "destination": [ "ed", 0 ],
                                    "source": [ "am0", 0 ]
                                }
                            },
                            {
                                "patchline": {
                                    "destination": [ "ed", 0 ],
                                    "source": [ "am1", 0 ]
                                }
                            },
                            {
                                "patchline": {
                                    "destination": [ "ed", 0 ],
                                    "source": [ "am10", 0 ]
                                }
                            },
                            {
                                "patchline": {
                                    "destination": [ "ed", 0 ],
                                    "source": [ "am2", 0 ]
                                }
                            },
                            {
                                "patchline": {
                                    "destination": [ "ed", 0 ],
                                    "source": [ "am3", 0 ]
                                }
                            },
                            {
                                "patchline": {
                                    "destination": [ "ed", 0 ],
                                    "source": [ "am4", 0 ]
                                }
                            },
                            {
                                "patchline": {
                                    "destination": [ "ed", 0 ],
                                    "source": [ "am5", 0 ]
                                }
                            },
                            {
                                "patchline": {
                                    "destination": [ "ed", 0 ],
                                    "source": [ "am6", 0 ]
                                }
                            },
                            {
                                "patchline": {
                                    "destination": [ "ed", 0 ],
                                    "source": [ "am7", 0 ]
                                }
                            },
                            {
                                "patchline": {
                                    "destination": [ "ed", 0 ],
                                    "source": [ "am8", 0 ]
                                }
                            },
                            {
                                "patchline": {
                                    "destination": [ "ed", 0 ],
                                    "source": [ "am9", 0 ]
                                }
                            }
                        ]
                    },
                    "patching_rect": [ 150.0, 20.0, 120.0, 22.0 ],
                    "text": "p attributes"
                }
            }
        ],
        "lines": [],
        "autosave": 0
    }
}