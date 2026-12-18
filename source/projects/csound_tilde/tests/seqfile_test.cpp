// SPDX-License-Identifier: LGPL-2.1-or-later
/* seqfile_test.cpp -- sequence file formats: round trips, PropertyTree-era files, bad input. */

#include "test.h"

#include "seqfile.h"

#include <cstring>

using namespace dvx;
using namespace dvx::seqfile;

static std::vector<Event> sample()
{
	std::vector<Event> v(4);
	v[0].type = EVENT_TYPE_CSOUND;  v[0].time = 0;  v[0].text = "i1 0 1 \"a<b>&c\"";
	v[1].type = EVENT_TYPE_CONTROL; v[1].time = 5;  v[1].name = "amp"; v[1].value = 0.25;
	v[2].type = EVENT_TYPE_STRING;  v[2].time = 9;  v[2].name = "file"; v[2].text = "it's \"x\"\n";
	v[3].type = EVENT_TYPE_MIDI;    v[3].time = 12; v[3].bytes = { 0x90, 60, 100 };
	return v;
}

static bool same(const std::vector<Event> & a, const std::vector<Event> & b)
{
	if(a.size() != b.size()) return false;
	for(size_t i = 0; i < a.size(); i++)
		if(a[i].type != b[i].type || a[i].time != b[i].time || a[i].name != b[i].name ||
		   a[i].text != b[i].text || a[i].value != b[i].value || a[i].bytes != b[i].bytes)
			return false;
	return true;
}

static void roundtrip(Format f)
{
	std::vector<Event> back;
	std::string err;
	CHECK(read(write(sample(), f), f, back, err));
	CHECK_EQ(err, std::string());
	CHECK(same(sample(), back));
}

TEST(seqfile_binary_roundtrip) { roundtrip(Binary); }
TEST(seqfile_xml_roundtrip) { roundtrip(Xml); }
TEST(seqfile_json_roundtrip) { roundtrip(Json); }

TEST(seqfile_empty_roundtrip)
{
	for(Format f : { Binary, Xml, Json })
	{
		std::vector<Event> back;
		std::string err;
		CHECK(read(write({}, f), f, back, err));
		CHECK_EQ(back.size(), (size_t)0);
	}
}

TEST(seqfile_format_for)
{
	CHECK_EQ((int)format_for("a.JSON"), (int)Json);
	CHECK_EQ((int)format_for("/x/b.xml"), (int)Xml);
	CHECK_EQ((int)format_for("c.seq"), (int)Binary);
	CHECK_EQ((int)format_for("xml"), (int)Binary);
}

/* As Boost.PropertyTree wrote them: values as text, midi bytes space-separated. */
TEST(seqfile_reads_propertytree_xml)
{
	const std::string xml =
		"<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"
		"<Events>\n"
		"    <Event>\n        <type>1</type>\n        <time>0</time>\n"
		"        <name>amp</name>\n        <value>0.5</value>\n    </Event>\n"
		"    <Event>\n        <type>2</type>\n        <time>3</time>\n"
		"        <size>2</size>\n        <bytes>192 7 </bytes>\n    </Event>\n"
		"    <Event><type>0</type><time>4</time><e>i &quot;x&quot; 0 1</e></Event>\n"
		"</Events>\n";
	std::vector<Event> v;
	std::string err;
	CHECK(read(xml, Xml, v, err));
	CHECK_EQ(v.size(), (size_t)3);
	if(v.size() != 3) return;
	CHECK_EQ(v[0].name, std::string("amp"));
	CHECK_EQ(v[0].value, 0.5);
	CHECK_EQ(v[1].bytes.size(), (size_t)2);
	CHECK_EQ((int)v[1].bytes[0], 192);
	CHECK_EQ(v[2].text, std::string("i \"x\" 0 1"));
}

TEST(seqfile_reads_propertytree_json)
{
	const std::string json =
		"{\n    \"Events\": {\n"
		"        \"Event\": {\n            \"type\": \"0\",\n            \"time\": \"0\",\n"
		"            \"e\": \"i1 0 1\"\n        },\n"
		"        \"Event\": {\n            \"type\": \"3\",\n            \"time\": \"2\",\n"
		"            \"name\": \"s\",\n            \"string\": \"a\\\\b \\u00e9\"\n        }\n"
		"    }\n}\n";
	std::vector<Event> v;
	std::string err;
	CHECK(read(json, Json, v, err));
	CHECK_EQ(v.size(), (size_t)2);
	if(v.size() != 2) return;
	CHECK_EQ(v[0].text, std::string("i1 0 1"));
	CHECK_EQ(v[1].text, std::string("a\\b \xc3\xa9"));

	CHECK(read("{\"Events\": \"\"}", Json, v, err));
}

/* An old binary file: magic, count, then type/time/data1/data2 blocks. */
static std::string old_binary(bool swap)
{
	auto put = [&](std::string & s, int v) {
		uint32_t u = (uint32_t)v;
		if(swap) u = __builtin_bswap32(u);
		s.append((const char *)&u, 4);
	};
	std::string s;
	put(s, 0x1357);
	put(s, 1);
	put(s, EVENT_TYPE_CONTROL);
	put(s, 7);
	put(s, 4); s.append("vol", 4);
	float f = 0.75f;
	uint32_t bits;
	memcpy(&bits, &f, 4);
	put(s, 4); put(s, (int)bits);
	return s;
}

TEST(seqfile_reads_binary_both_endians)
{
	for(bool swap : { false, true })
	{
		std::vector<Event> v;
		std::string err;
		CHECK(read(old_binary(swap), Binary, v, err));
		CHECK_EQ(v.size(), (size_t)1);
		if(v.size() != 1) continue;
		CHECK_EQ(v[0].name, std::string("vol"));
		CHECK_EQ(v[0].time, 7);
		CHECK_EQ(v[0].value, 0.75);
	}
}

TEST(seqfile_rejects_bad_binary)
{
	std::vector<Event> v;
	std::string err;
	CHECK(!read("", Binary, v, err));
	CHECK(!read("abcdefgh", Binary, v, err));

	// A data1 length past the end of the file.
	std::string s = old_binary(false);
	const int huge = 1 << 30;
	memcpy(&s[16], &huge, 4);
	v.clear();
	CHECK(!read(s, Binary, v, err));
	CHECK(v.empty());

	// Truncated in the middle of an event.
	v.clear();
	CHECK(!read(old_binary(false).substr(0, 20), Binary, v, err));

	// A midi event longer than three bytes.
	Event big;
	big.type = EVENT_TYPE_MIDI;
	big.bytes = { 1, 2, 3, 4 };
	v.clear();
	CHECK(!read(write({ big }, Binary), Binary, v, err));
}

TEST(seqfile_rejects_bad_text)
{
	std::vector<Event> v;
	std::string err;
	CHECK(!read("<Events><Event><type>1</type></Event></Events>", Xml, v, err));
	CHECK(!read("<Events><Event></Events>", Xml, v, err));
	CHECK(!read("<Other/>", Xml, v, err));
	CHECK(!read("{\"Events\": {\"Event\": {\"type\": \"9\", \"time\": \"0\"}}}", Json, v, err));
	CHECK(!read("{\"Events\": ", Json, v, err));
	CHECK(!read("[1, 2]", Json, v, err));
}
