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
        "rect": [ 100.0, 100.0, 900.0, 900.0 ],
        "gridsize": [ 15.0, 15.0 ],
        "boxes": [
            {
                "box": {
                    "id": "obj-1",
                    "maxclass": "comment",
                    "patching_rect": [ 20.0, 15.0, 600.0, 22.0 ],
                    "text": "csnd_code test",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "fontsize": 16.0
                }
            },
            {
                "box": {
                    "id": "obj-2",
                    "maxclass": "comment",
                    "patching_rect": [ 20.0, 42.0, 640.0, 50.0 ],
                    "text": "Automated (runs on load, DSP on): evalblock in an instr, eval of a csd and evalblock on a score line, each sent to csound~ and checked with evalcode. The UI checks are manual.",
                    "numinlets": 1,
                    "numoutlets": 0
                }
            },
            {
                "box": {
                    "id": "lb",
                    "maxclass": "newobj",
                    "patching_rect": [ 20.0, 100.0, 72.0, 22.0 ],
                    "text": "loadbang",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "bang" ]
                }
            },
            {
                "box": {
                    "id": "lbd",
                    "maxclass": "newobj",
                    "patching_rect": [ 20.0, 130.0, 86.0, 22.0 ],
                    "text": "delay 1000",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "bang" ]
                }
            },
            {
                "box": {
                    "id": "rerun",
                    "maxclass": "message",
                    "patching_rect": [ 110.0, 130.0, 44.0, 22.0 ],
                    "text": "bang",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-6",
                    "maxclass": "comment",
                    "patching_rect": [ 150.0, 130.0, 60.0, 22.0 ],
                    "text": "rerun",
                    "numinlets": 1,
                    "numoutlets": 0
                }
            },
            {
                "box": {
                    "id": "js",
                    "maxclass": "newobj",
                    "patching_rect": [ 20.0, 170.0, 160.0, 22.0 ],
                    "text": "js cstest.js editor",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "sum",
                    "maxclass": "message",
                    "patching_rect": [ 20.0, 205.0, 400.0, 22.0 ],
                    "text": "editor: not run",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "dl",
                    "maxclass": "newobj",
                    "patching_rect": [ 200.0, 170.0, 60.0, 22.0 ],
                    "text": "deferlow",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "dspon",
                    "maxclass": "message",
                    "patching_rect": [ 440.0, 100.0, 80.0, 22.0 ],
                    "text": "; dsp start",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "varname": "dspon"
                }
            },
            {
                "box": {
                    "id": "dspoff",
                    "maxclass": "message",
                    "patching_rect": [ 530.0, 100.0, 80.0, 22.0 ],
                    "text": "; dsp stop",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "varname": "dspoff"
                }
            },
            {
                "box": {
                    "id": "cs",
                    "maxclass": "newobj",
                    "patching_rect": [ 20.0, 470.0, 200.0, 22.0 ],
                    "text": "csound~",
                    "numinlets": 2,
                    "numoutlets": 6,
                    "outlettype": [ "signal", "signal", "", "int", "bang", "bang" ],
                    "varname": "cs"
                }
            },
            {
                "box": {
                    "id": "obj-13",
                    "maxclass": "newobj",
                    "patching_rect": [ 20.0, 530.0, 93.0, 22.0 ],
                    "text": "prepend msg",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-14",
                    "maxclass": "newobj",
                    "patching_rect": [ 120.0, 530.0, 100.0, 22.0 ],
                    "text": "prepend midi",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-15",
                    "maxclass": "message",
                    "patching_rect": [ 220.0, 530.0, 72.0, 22.0 ],
                    "text": "compiled",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-16",
                    "maxclass": "message",
                    "patching_rect": [ 310.0, 530.0, 44.0, 22.0 ],
                    "text": "done",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "ed_ins",
                    "maxclass": "csnd_code",
                    "patching_rect": [ 20.0, 250.0, 240.0, 200.0 ],
                    "varname": "ed_ins",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "csnd_code_text": "instr 2\n  giMark = 77\nendin\n",
                    "csnd_code_caret": 10,
                    "csnd_code_scroll": 0.0
                }
            },
            {
                "box": {
                    "id": "ed_csd",
                    "maxclass": "csnd_code",
                    "patching_rect": [ 270.0, 250.0, 240.0, 200.0 ],
                    "varname": "ed_csd",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "csnd_code_text": "<CsoundSynthesizer>\n<CsInstruments>\ngiMark = 5\n\ninstr 1\n  giMark = p4\nendin\n</CsInstruments>\n<CsScore>\ni1 0 0.05 9\n</CsScore>\n</CsoundSynthesizer>\n",
                    "csnd_code_caret": 0,
                    "csnd_code_scroll": 0.0
                }
            },
            {
                "box": {
                    "id": "ed_sco",
                    "maxclass": "csnd_code",
                    "patching_rect": [ 520.0, 250.0, 240.0, 200.0 ],
                    "varname": "ed_sco",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "csnd_code_text": "<CsoundSynthesizer>\n<CsInstruments>\ngiMark = 5\n\ninstr 1\n  giMark = p4\nendin\n</CsInstruments>\n<CsScore>\ni1 0 0.05 12\n</CsScore>\n</CsoundSynthesizer>\n",
                    "csnd_code_caret": 103,
                    "csnd_code_scroll": 0.0
                }
            },
            {
                "box": {
                    "id": "obj-20",
                    "maxclass": "newobj",
                    "patching_rect": [ 300.0, 470.0, 86.0, 22.0 ],
                    "text": "prepend ed",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-21",
                    "maxclass": "comment",
                    "patching_rect": [ 20.0, 570.0, 420.0, 280.0 ],
                    "text": "Manual checks in the scratch editor (right). Click it to focus.\n1. Colors: instr/endin/if keyword; oscili function; aSig, kEnv variable; p4 pfield; ; comment; \"str\" string; 0.5 number.\n2. Type \"osc\" then Tab: a list with oscil, oscili. Tab or Return accepts.\n3. Return after \"instr 3\" keeps the indent; typing \"endin\" on an indented line moves it to column 0.\n4. Inside \"if kEnv > 0 then\", \"else\" and \"endif\" line up with \"if\".\n5. Caret beside ( or [ highlights the matching bracket.\n6. Cmd-Shift-Return sends the document; with a selection, only the selection ([print csnd_code] shows it).\n7. Cmd-Return inside instr 3 flashes the block and prints \"orc instr 3 ...\"; Shift-Return sends only the caret line.\n8. Cmd-Z undoes, Cmd-Shift-Z redoes.\n9. Right-click: Save As writes a .csd; Open reads it back.\n10. Save this patcher, close, reopen: text, caret and scroll are restored.\n11. Click the theme and fontsize messages: colors and size change at once.",
                    "numinlets": 1,
                    "numoutlets": 0
                }
            },
            {
                "box": {
                    "id": "scratch",
                    "maxclass": "csnd_code",
                    "patching_rect": [ 460.0, 600.0, 420.0, 250.0 ],
                    "varname": "scratch",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "csnd_code_text": "instr 3\n  kEnv linseg 0, p3/2, 1, p3/2, 0\n  if kEnv > 0.5 then\n    kEnv = 0.5\n  else\n    kEnv = kEnv * 0.5\n  endif\n  aSig oscili kEnv * p4, 440 ; comment\n  prints \"str\\n\"\n  outs aSig, aSig\nendin\n",
                    "csnd_code_caret": 0,
                    "csnd_code_scroll": 0.0
                }
            },
            {
                "box": {
                    "id": "obj-23",
                    "maxclass": "newobj",
                    "patching_rect": [ 460.0, 860.0, 121.0, 22.0 ],
                    "text": "print csnd_code",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "outlettype": []
                }
            },
            {
                "box": {
                    "id": "obj-24",
                    "maxclass": "message",
                    "patching_rect": [ 460.0, 570.0, 85.0, 22.0 ],
                    "text": "theme dracula",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-25",
                    "maxclass": "message",
                    "patching_rect": [ 550.0, 570.0, 85.0, 22.0 ],
                    "text": "theme nord",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-26",
                    "maxclass": "message",
                    "patching_rect": [ 640.0, 570.0, 85.0, 22.0 ],
                    "text": "theme onedark",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-27",
                    "maxclass": "message",
                    "patching_rect": [ 730.0, 570.0, 85.0, 22.0 ],
                    "text": "fontsize 16",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-28",
                    "maxclass": "message",
                    "patching_rect": [ 820.0, 570.0, 85.0, 22.0 ],
                    "text": "fontsize 12",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            }
        ],
        "lines": [
            {
                "patchline": {
                    "destination": [ "lbd", 0 ],
                    "source": [ "lb", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "js", 0 ],
                    "source": [ "lbd", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "js", 0 ],
                    "source": [ "rerun", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "sum", 0 ],
                    "source": [ "js", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "js", 0 ],
                    "source": [ "dl", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-13", 0 ],
                    "source": [ "cs", 2 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "dl", 0 ],
                    "source": [ "obj-13", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-14", 0 ],
                    "source": [ "cs", 3 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "dl", 0 ],
                    "source": [ "obj-14", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-15", 0 ],
                    "source": [ "cs", 4 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "dl", 0 ],
                    "source": [ "obj-15", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-16", 0 ],
                    "source": [ "cs", 5 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "dl", 0 ],
                    "source": [ "obj-16", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "cs", 0 ],
                    "source": [ "ed_ins", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "cs", 0 ],
                    "source": [ "ed_csd", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "cs", 0 ],
                    "source": [ "ed_sco", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-20", 0 ],
                    "source": [ "ed_ins", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-20", 0 ],
                    "source": [ "ed_csd", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-20", 0 ],
                    "source": [ "ed_sco", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "dl", 0 ],
                    "source": [ "obj-20", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-23", 0 ],
                    "source": [ "scratch", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "scratch", 0 ],
                    "source": [ "obj-24", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "scratch", 0 ],
                    "source": [ "obj-25", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "scratch", 0 ],
                    "source": [ "obj-26", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "scratch", 0 ],
                    "source": [ "obj-27", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "scratch", 0 ],
                    "source": [ "obj-28", 0 ]
                }
            }
        ]
    }
}