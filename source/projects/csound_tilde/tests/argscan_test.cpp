// SPDX-License-Identifier: LGPL-2.1-or-later
/* argscan_test.cpp -- flags by option structure; file names are never flags. */

#include "test.h"

#include "argscan.h"

using namespace dvx::argscan;
using L = std::list<std::string>;

TEST(argscan_file_names_are_not_flags)
{
	const Flags f = scan(L{"synth-osc.csd", "drum-mix.orc", "x-gM-F-T.sco", "a-+rtmidi.csd"});
	CHECK(!f.render);
	CHECK(!f.d);
	CHECK(!f.g);
	CHECK(!f.M);
	CHECK(!f.F);
	CHECK(!f.T);
	CHECK(!f.rtmidi);
}

TEST(argscan_short_flags)
{
	const Flags f = scan(L{"-d", "-g", "-M0", "-Fin.mid", "-T", "-+rtmidi=null"});
	CHECK(f.d && f.g && f.M && f.F && f.T && f.rtmidi);
	CHECK(scan(L{"-dm0"}).d); // clustered: the first letter counts
}

TEST(argscan_long_flags)
{
	const Flags f = scan(L{"--nodisplays", "--asciidisplay", "--midi-device=0", "--midifile=a.mid",
	                       "--terminate-on-midi"});
	CHECK(f.d && f.g && f.M && f.F && f.T);
	CHECK(!scan(L{"--displays"}).d);
}

TEST(argscan_render)
{
	CHECK(scan(L{"-oout.wav"}).render);
	CHECK(scan(L{"-o", "out.wav", "synth.csd"}).render);
	CHECK(scan(L{"--output=out.wav"}).render);
	CHECK(!scan(L{"-o", "dacapo.wav"}).render); // Csound treats any "dac..." name as a device
	CHECK(!scan(L{"-odac"}).render);
	CHECK(!scan(L{"-odac:Built-in"}).render);
	CHECK(!scan(L{"-o", "dac0"}).render);
	CHECK(!scan(L{"-o", "devaudio"}).render);
	CHECK(!scan(L{"--output=dac"}).render);
	CHECK(!scan(L{"-o"}).render);
	CHECK(!scan(L{"-oout.wav", "-odac"}).render); // the last -o wins
	CHECK(!scan(L{"-o", "-d"}).d);                // a separate -o value is not a flag
}

TEST(argscan_file_kind)
{
	CHECK(file_kind("synth-osc.csd", "") == FileKind::Csd);
	CHECK(file_kind("/a/b/X.CSD", "-d") == FileKind::Csd);
	CHECK(file_kind("x.Orc", "csound") == FileKind::Orc);
	CHECK(file_kind("x.sco", "x.orc") == FileKind::Sco);
	CHECK(file_kind("x.csd.bak", "") == FileKind::None);
	CHECK(file_kind("my.csd.d/x.wav", "") == FileKind::None);
	CHECK(file_kind("-ox.sco", "") == FileKind::None);
	CHECK(file_kind("x.sco", "-o") == FileKind::None);
	CHECK(file_kind("x.orc", "-i") == FileKind::None);
	CHECK(file_kind("", "") == FileKind::None);
}

TEST(argscan_without_sr_kr)
{
	const L in{"csound", "-r", "44100", "-k4410", "--sample-rate=48000", "--control-rate=1500",
	           "-r96000", "-k", "100", "-+rtmidi=null", "--ksmps=32", "drum-kit.csd", "-M0"};
	const L want{"csound", "-+rtmidi=null", "--ksmps=32", "drum-kit.csd", "-M0"};
	CHECK(without_sr_kr(in) == want);
	CHECK(without_sr_kr(L{"csound", "-r"}) == L{"csound"});
}
