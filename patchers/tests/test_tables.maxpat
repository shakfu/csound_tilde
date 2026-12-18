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
        "rect": [ 100.0, 100.0, 900.0, 480.0 ],
        "gridsize": [ 15.0, 15.0 ],
        "boxes": [
            {
                "box": {
                    "id": "obj-1",
                    "maxclass": "comment",
                    "patching_rect": [ 20.0, 15.0, 600.0, 22.0 ],
                    "text": "csound~ test: tables",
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
                    "text": "With DSP off: wsidx, rsidx, readbuf, writebuf and loadsamp against ftgen tables, three buffer~ objects and fixtures/ramp.wav. Runs on load.",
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
                    "text": "js cstest.js tables",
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
                    "text": "tables: not run",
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
                    "patching_rect": [ 20.0, 260.0, 200.0, 22.0 ],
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
                    "patching_rect": [ 20.0, 320.0, 93.0, 22.0 ],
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
                    "patching_rect": [ 120.0, 320.0, 100.0, 22.0 ],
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
                    "patching_rect": [ 220.0, 320.0, 72.0, 22.0 ],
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
                    "patching_rect": [ 310.0, 320.0, 44.0, 22.0 ],
                    "text": "done",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ]
                }
            },
            {
                "box": {
                    "id": "obj-17",
                    "maxclass": "newobj",
                    "patching_rect": [ 20.0, 380.0, 135.0, 22.0 ],
                    "text": "buffer~ cstest_tb",
                    "numinlets": 1,
                    "numoutlets": 2,
                    "outlettype": [ "float", "bang" ]
                }
            },
            {
                "box": {
                    "id": "obj-18",
                    "maxclass": "newobj",
                    "patching_rect": [ 170.0, 380.0, 142.0, 22.0 ],
                    "text": "buffer~ cstest_tb2",
                    "numinlets": 1,
                    "numoutlets": 2,
                    "outlettype": [ "float", "bang" ]
                }
            },
            {
                "box": {
                    "id": "obj-19",
                    "maxclass": "newobj",
                    "patching_rect": [ 320.0, 380.0, 142.0, 22.0 ],
                    "text": "buffer~ cstest_src",
                    "numinlets": 1,
                    "numoutlets": 2,
                    "outlettype": [ "float", "bang" ]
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
            }
        ]
    }
}