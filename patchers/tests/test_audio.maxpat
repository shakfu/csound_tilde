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
        "rect": [ 100.0, 100.0, 900.0, 600.0 ],
        "gridsize": [ 15.0, 15.0 ],
        "boxes": [
            {
                "box": {
                    "id": "obj-1",
                    "maxclass": "comment",
                    "patching_rect": [ 20.0, 15.0, 600.0, 22.0 ],
                    "text": "csound~ test: audio",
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
                    "text": "Turns DSP on, runs live code through csound~ and checks signals, channels, score events, MIDI in and out, bypass and stop. Turns DSP off when done. Runs on load.",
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
                    "text": "js cstest.js audio",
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
                    "text": "audio: not run",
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
                    "id": "obj-12",
                    "maxclass": "newobj",
                    "patching_rect": [ 20.0, 260.0, 72.0, 22.0 ],
                    "text": "sig~ 0.4",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "signal" ]
                }
            },
            {
                "box": {
                    "id": "obj-13",
                    "maxclass": "newobj",
                    "patching_rect": [ 120.0, 260.0, 79.0, 22.0 ],
                    "text": "sig~ -0.2",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "signal" ]
                }
            },
            {
                "box": {
                    "id": "cs",
                    "maxclass": "newobj",
                    "patching_rect": [ 20.0, 300.0, 200.0, 22.0 ],
                    "text": "csound~ @i 2 @o 2",
                    "numinlets": 2,
                    "numoutlets": 6,
                    "outlettype": [ "signal", "signal", "", "int", "bang", "bang" ],
                    "varname": "cs"
                }
            },
            {
                "box": {
                    "id": "obj-15",
                    "maxclass": "newobj",
                    "patching_rect": [ 20.0, 360.0, 93.0, 22.0 ],
                    "text": "prepend msg",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-16",
                    "maxclass": "newobj",
                    "patching_rect": [ 120.0, 360.0, 100.0, 22.0 ],
                    "text": "prepend midi",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-17",
                    "maxclass": "message",
                    "patching_rect": [ 220.0, 360.0, 72.0, 22.0 ],
                    "text": "compiled",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-18",
                    "maxclass": "message",
                    "patching_rect": [ 310.0, 360.0, 44.0, 22.0 ],
                    "text": "done",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-19",
                    "maxclass": "newobj",
                    "patching_rect": [ 20.0, 400.0, 100.0, 22.0 ],
                    "text": "snapshot~ 20",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-20",
                    "maxclass": "newobj",
                    "patching_rect": [ 20.0, 430.0, 100.0, 22.0 ],
                    "text": "prepend out1",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-21",
                    "maxclass": "newobj",
                    "patching_rect": [ 140.0, 400.0, 100.0, 22.0 ],
                    "text": "snapshot~ 20",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-22",
                    "maxclass": "newobj",
                    "patching_rect": [ 140.0, 430.0, 100.0, 22.0 ],
                    "text": "prepend out2",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-23",
                    "maxclass": "comment",
                    "patching_rect": [ 440.0, 270.0, 240.0, 22.0 ],
                    "text": "bypass with 1 inlet and 2 outlets",
                    "numinlets": 1,
                    "numoutlets": 0
                }
            },
            {
                "box": {
                    "id": "byp",
                    "maxclass": "newobj",
                    "patching_rect": [ 440.0, 300.0, 200.0, 22.0 ],
                    "text": "csound~ @i 1 @o 2 @bypass 1",
                    "numinlets": 1,
                    "numoutlets": 6,
                    "outlettype": [ "signal", "signal", "", "int", "bang", "bang" ],
                    "varname": "byp"
                }
            },
            {
                "box": {
                    "id": "obj-25",
                    "maxclass": "newobj",
                    "patching_rect": [ 440.0, 400.0, 100.0, 22.0 ],
                    "text": "snapshot~ 20",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-26",
                    "maxclass": "newobj",
                    "patching_rect": [ 440.0, 430.0, 86.0, 22.0 ],
                    "text": "prepend b1",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-27",
                    "maxclass": "newobj",
                    "patching_rect": [ 560.0, 400.0, 100.0, 22.0 ],
                    "text": "snapshot~ 20",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-28",
                    "maxclass": "newobj",
                    "patching_rect": [ 560.0, 430.0, 86.0, 22.0 ],
                    "text": "prepend b2",
                    "numinlets": 1,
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
                    "destination": [ "obj-15", 0 ],
                    "source": [ "cs", 2 ]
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
                    "source": [ "cs", 3 ]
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
                    "destination": [ "obj-17", 0 ],
                    "source": [ "cs", 4 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "dl", 0 ],
                    "source": [ "obj-17", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-18", 0 ],
                    "source": [ "cs", 5 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "dl", 0 ],
                    "source": [ "obj-18", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "cs", 0 ],
                    "source": [ "obj-12", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "cs", 1 ],
                    "source": [ "obj-13", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-19", 0 ],
                    "source": [ "cs", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-20", 0 ],
                    "source": [ "obj-19", 0 ]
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
                    "destination": [ "obj-21", 0 ],
                    "source": [ "cs", 1 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-22", 0 ],
                    "source": [ "obj-21", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "dl", 0 ],
                    "source": [ "obj-22", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "byp", 0 ],
                    "source": [ "obj-12", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-25", 0 ],
                    "source": [ "byp", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-26", 0 ],
                    "source": [ "obj-25", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "dl", 0 ],
                    "source": [ "obj-26", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-27", 0 ],
                    "source": [ "byp", 1 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-28", 0 ],
                    "source": [ "obj-27", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "dl", 0 ],
                    "source": [ "obj-28", 0 ]
                }
            }
        ]
    }
}