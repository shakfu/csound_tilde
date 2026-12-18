// SPDX-License-Identifier: LGPL-2.1-or-later
/* csound7_test.cpp -- the Csound 7 calls csound~ makes, in the order it makes them,
 * against the vendored framework, without Max. Also compiles every help and example
 * .csd, since Csound 7 dropped some Csound 6 opcodes. */

#include "test.h"

#include "csound.h"
#include "csound_type_system.h"

#include <cmath>
#include <cstring>
#include <dirent.h>
#include <fstream>
#include <iterator>
#include <string>

#ifndef CSOUND_TILDE_ROOT
#error "CSOUND_TILDE_ROOT must name the repository root"
#endif

namespace {

struct Host
{
	std::string lines;
	std::string out_name, out_string;
	double out_value = -1;
};

void message(CSOUND *cs, int32_t, const char *s)
{
	((Host *)csoundGetHostData(cs))->lines += s;
}

bool is_string(const void *type)
{
	const CS_TYPE *t = (const CS_TYPE *)type;
	return t && t->varTypeName && strcmp(t->varTypeName, "S") == 0;
}

void invalue(CSOUND *, const char *name, void *val, const void *type)
{
	if(is_string(type)) strcpy((char *)val, "from-host");
	else *(cs_float *)val = strcmp(name, "in") == 0 ? 0.5 : 0;
}

void outvalue(CSOUND *cs, const char *name, void *val, const void *type)
{
	Host *h = (Host *)csoundGetHostData(cs);
	h->out_name = name;
	if(is_string(type)) h->out_string = (const char *)val;
	else h->out_value = *(cs_float *)val;
}

int midi_open(CSOUND *, void **user, const char *) { *user = nullptr; return 0; }
int midi_read(CSOUND *, void *, unsigned char *, int) { return 0; }
int midi_write(CSOUND *, void *, const unsigned char *, int n) { return n; }
int midi_close(CSOUND *, void *) { return 0; }

/* What CsoundObject::Compile() does in live mode, before csoundStart().
 * Host MIDI fails to open unless the external MIDI callbacks are installed. */
CSOUND *live(Host &h, int nchnls = 2, int nchnls_i = 1)
{
	CSOUND *cs = csoundCreate(&h, nullptr);
	csoundSetMessageStringCallback(cs, message);
	csoundSetInputChannelCallback(cs, invalue);
	csoundSetOutputChannelCallback(cs, outvalue);
	csoundSetHostAudioIO(cs);
	csoundSetHostMIDIIO(cs);
	csoundSetExternalMidiInOpenCallback(cs, midi_open);
	csoundSetExternalMidiReadCallback(cs, midi_read);
	csoundSetExternalMidiInCloseCallback(cs, midi_close);
	csoundSetExternalMidiOutOpenCallback(cs, midi_open);
	csoundSetExternalMidiWriteCallback(cs, midi_write);
	csoundSetExternalMidiOutCloseCallback(cs, midi_close);
	for(const char *o : { "-g", "-+rtmidi=null", "-M0", "--sample-rate=48000", "--ksmps=32", "--0dbfs=1" })
		csoundSetOption(cs, o);
	char opt[32];
	snprintf(opt, sizeof opt, "--nchnls=%d", nchnls);
	csoundSetOption(cs, opt);
	snprintf(opt, sizeof opt, "--nchnls_i=%d", nchnls_i);
	csoundSetOption(cs, opt);
	return cs;
}

} // namespace

/* Performing an engine that failed to start crashes, so stop the test there. */
#define START(cs, h)                                                                                                   \
	do {                                                                                                               \
		const int err_ = csoundStart(cs);                                                                              \
		CHECK_EQ(err_, 0);                                                                                             \
		if (err_ != 0) {                                                                                               \
			std::fprintf(stderr, "%s\n", (h).lines.c_str());                                                           \
			csoundDestroy(cs);                                                                                         \
			return;                                                                                                    \
		}                                                                                                              \
	} while (0)

TEST(csound7_live_mode)
{
	Host h;
	CSOUND *cs = live(h);
	START(cs, h);
	CHECK_EQ((int)csoundGetChannels(cs, 0), 2);
	CHECK_EQ((int)csoundGetChannels(cs, 1), 1);
	CHECK_EQ((int)csoundGetKsmps(cs), 32);
	CHECK_EQ(csoundGetSr(cs), 48000.0);
	CHECK_EQ(csoundGet0dBFS(cs), 1.0);

	// orc: a tone on the left channel, input copied to the right.
	CHECK_EQ(csoundCompileOrc(cs, "instr 1\na1 = inch(1)\nouts(oscili(0.5, 1000), a1)\nendin\n", 0), 0);
	csoundEventString(cs, "i1 0 1", 0);
	cs_float *spin = csoundGetSpin(cs);
	for(int i = 0; i < 32; i++) spin[i] = 0.25; // nchnls_i = 1: one sample per frame
	CHECK_EQ(csoundPerformKsmps(cs), 0);
	CHECK_EQ(csoundPerformKsmps(cs), 0);
	const cs_float *spout = csoundGetSpout(cs);
	double peak = 0;
	for(int i = 0; i < 32; i++) peak = std::fmax(peak, std::fabs(spout[2 * i]));
	CHECK(peak > 0.1);
	CHECK_EQ(spout[2 * 31 + 1], 0.25); // nchnls_i = 1 strides spin by one; Csound leaves spin as written

	CHECK(csoundCompileOrc(cs, "instr 2\nnot_an_opcode 1\nendin\n", 0) != 0);
	csoundReset(cs);
	csoundDestroy(cs);
}

TEST(csound7_compile_needs_start)
{
	Host h;
	CSOUND *cs = csoundCreate(&h, nullptr);
	csoundSetMessageStringCallback(cs, message);
	const std::string csd = std::string(CSOUND_TILDE_ROOT) + "/help/csound~/audio.csd";
	const char *argv[] = { "csound", "-g", "-n", csd.c_str() };
	CHECK_EQ(csoundCompile(cs, 4, argv), 0);
	CHECK(csoundPerformKsmps(cs) < 0); // not started
	START(cs, h);
	CHECK_EQ(csoundPerformKsmps(cs), 0);
	csoundDestroy(cs);
}

/* channel.cpp: control channels by cs_float*, string channels by STRINGDAT*. */
TEST(csound7_channel_pointers)
{
	Host h;
	CSOUND *cs = live(h);
	START(cs, h);
	CHECK_EQ(csoundCompileOrc(cs,
		"chn_k \"k\", 3\nchn_S \"s\", 3\n"
		"instr 1\nchnset(chnget:k(\"k\") * 2, \"k2\")\nSv = chnget:S(\"s\")\nchnset(strcat(Sv, \"!\"), \"s2\")\nendin\n", 0), 0);

	controlChannelInfo_t *list = nullptr;
	const int n = csoundListChannels(cs, &list);
	int controls = 0, strings = 0;
	for(int i = 0; i < n; i++)
	{
		const int kind = list[i].type & CSOUND_CHANNEL_TYPE_MASK;
		controls += kind == CSOUND_CONTROL_CHANNEL;
		strings += kind == CSOUND_STRING_CHANNEL;
	}
	csoundDeleteChannelList(cs, list);
	CHECK_EQ(controls, 1);
	CHECK_EQ(strings, 1);

	void *k = nullptr, *s = nullptr;
	CHECK_EQ(csoundGetChannelPtr(cs, &k, "k", CSOUND_CONTROL_CHANNEL | CSOUND_INPUT_CHANNEL), 0);
	CHECK_EQ(csoundGetChannelPtr(cs, &s, "s", CSOUND_STRING_CHANNEL | CSOUND_INPUT_CHANNEL), 0);
	// A string channel cannot be bound as a control channel.
	void *wrong = nullptr;
	CHECK(csoundGetChannelPtr(cs, &wrong, "s", CSOUND_CONTROL_CHANNEL | CSOUND_INPUT_CHANNEL) != 0);
	CHECK(wrong == nullptr);

	*(cs_float *)k = 21;
	csoundSetStringData(cs, (STRINGDAT *)s, "hey");
	csoundEventString(cs, "i1 0 0.01", 0);
	CHECK_EQ(csoundPerformKsmps(cs), 0);
	CHECK_EQ(csoundPerformKsmps(cs), 0);

	void *k2 = nullptr, *s2 = nullptr;
	CHECK_EQ(csoundGetChannelPtr(cs, &k2, "k2", CSOUND_CONTROL_CHANNEL | CSOUND_OUTPUT_CHANNEL), 0);
	CHECK_EQ(csoundGetChannelPtr(cs, &s2, "s2", CSOUND_STRING_CHANNEL | CSOUND_OUTPUT_CHANNEL), 0);
	CHECK_EQ(*(cs_float *)k2, 42.0);
	CHECK_EQ(std::string(csoundGetStringData(cs, (STRINGDAT *)s2)), std::string("hey!"));
	csoundDestroy(cs);
}

/* invalue/outvalue: the CS_TYPE distinguishes string from control. */
TEST(csound7_invalue_outvalue)
{
	Host h;
	CSOUND *cs = live(h);
	START(cs, h);
	CHECK_EQ(csoundCompileOrc(cs,
		"instr 1\nk1 invalue \"in\"\noutvalue \"out\", k1 * 4\nendin\n"
		"instr 2\nS1 invalue \"sin\"\noutvalue \"sout\", S1\nendin\n", 0), 0);
	csoundEventString(cs, "i1 0 0.01", 0);
	for(int i = 0; i < 3; i++) csoundPerformKsmps(cs);
	CHECK_EQ(h.out_name, std::string("out"));
	CHECK_EQ(h.out_value, 2.0);
	csoundEventString(cs, "i2 0 0.01", 0);
	for(int i = 0; i < 3; i++) csoundPerformKsmps(cs);
	CHECK_EQ(h.out_name, std::string("sout"));
	CHECK_EQ(h.out_string, std::string("from-host"));
	csoundDestroy(cs);
}

/* CsoundTable.cpp: tables via ftgen in csoundEvalCode; sound files via GEN01. */
TEST(csound7_tables_by_evalcode)
{
	Host h;
	CSOUND *cs = live(h);
	START(cs, h);
	CHECK_EQ(csoundEvalCode(cs, "itab ftgen 7, 0, 1025, -7, 0, 1025, 0\nreturn itab"), 7.0);
	cs_float *t = nullptr;
	CHECK_EQ(csoundGetTable(cs, &t, 7), 1024); // flen excludes the guard point

	const char *aiff = "\"/System/Library/Sounds/Ping.aiff\"";
	const double sr = csoundEvalCode(cs, (std::string("return filesr(") + aiff + ")").c_str());
	const double chans = csoundEvalCode(cs, (std::string("return filenchnls(") + aiff + ")").c_str());
	const double len = csoundEvalCode(cs, (std::string("return filelen(") + aiff + ")").c_str());
	CHECK(sr > 0);
	CHECK(chans >= 1);
	CHECK(len > 0);

	char code[256];
	snprintf(code, sizeof code, "itab ftgen 0, 0, 2048, -1, %s, 0, 0, 1\nreturn itab", aiff);
	const int scratch = (int)csoundEvalCode(cs, code);
	CHECK(scratch > 0);
	CHECK_EQ(csoundGetTable(cs, &t, scratch), 2048);
	snprintf(code, sizeof code, "ftfree %d, 0", scratch);
	csoundEvalCode(cs, code);
	CHECK_EQ(csoundEvalCode(cs, "return filesr(\"/no/such/file.wav\")"), 0.0);
	csoundDestroy(cs);
}

TEST(csound7_csd_text_while_running)
{
	Host h;
	CSOUND *cs = live(h);
	START(cs, h);
	const char *csd =
		"<CsoundSynthesizer>\n<CsInstruments>\ninstr 3\nchnset(k(p4), \"y\")\nendin\n</CsInstruments>\n"
		"<CsScore>\ni3 0 1 0.75\n</CsScore>\n</CsoundSynthesizer>\n";
	CHECK_EQ(csoundCompileCSD(cs, csd, 1, 0), 0);
	for(int i = 0; i < 3; i++) csoundPerformKsmps(cs);
	int err = 0;
	CHECK_EQ(csoundGetControlChannel(cs, "y", &err), 0.75);
	csoundDestroy(cs);
}

/* csnd_code's score spans: several lines, comments, through csoundEventString. */
TEST(csound7_score_text)
{
	Host h;
	CSOUND *cs = live(h);
	START(cs, h);
	CHECK_EQ(csoundCompileOrc(cs, "instr 4\nchnset(k(p4), \"a\")\nendin\ninstr 5\nchnset(k(p4), \"b\")\nendin\n", 0), 0);
	csoundEventString(cs, "i4 0 1 0.25 ; first\ni5 0 1 0.5 /* second */\n", 0);
	for(int i = 0; i < 3; i++) csoundPerformKsmps(cs);
	int err = 0;
	CHECK_EQ(csoundGetControlChannel(cs, "a", &err), 0.25);
	CHECK_EQ(csoundGetControlChannel(cs, "b", &err), 0.5);
	csoundDestroy(cs);
}

static std::string read_file(const std::string &path)
{
	std::ifstream f(path, std::ios::binary);
	return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

static void compile_dir(const std::string &dir)
{
	DIR *d = opendir(dir.c_str());
	CHECK(d != nullptr);
	if(!d) return;
	while(dirent *e = readdir(d))
	{
		const std::string name = e->d_name;
		if(name.size() < 5 || name.compare(name.size() - 4, 4, ".csd") != 0) continue;
		Host h;
		const std::string path = dir + "/" + name;
		int err;
		CSOUND *cs;
		if(read_file(path).find("<CsoundSynthesizer>") == std::string::npos)
		{
			// An orchestra fragment (utility.csd holds UDOs): compile it into a live engine.
			cs = live(h);
			START(cs, h);
			err = csoundCompileOrc(cs, read_file(path).c_str(), 0);
		}
		else
		{
			cs = csoundCreate(&h, nullptr);
			csoundSetMessageStringCallback(cs, message);
			const char *argv[] = { "csound", "-g", "-n", "-+rtmidi=null", "-M0", path.c_str() };
			err = csoundCompile(cs, 6, argv);
		}
		if(err != 0)
			std::fprintf(stderr, "%s failed to compile:\n%s\n", path.c_str(), h.lines.c_str());
		CHECK_EQ(err, 0);
		csoundDestroy(cs);
	}
	closedir(d);
}

TEST(csound7_help_csds_compile) { compile_dir(std::string(CSOUND_TILDE_ROOT) + "/help/csound~"); }
TEST(csound7_example_csds_compile) { compile_dir(std::string(CSOUND_TILDE_ROOT) + "/examples"); }
