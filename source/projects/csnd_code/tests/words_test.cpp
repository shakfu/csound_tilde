// SPDX-License-Identifier: MIT
/* words_test.cpp -- local completion source: scan, ranking, kinds. */

#include "test.h"

#include "core/words.h"

#include <algorithm>

using namespace csc;
using std::string;

static string labels(const std::vector<CompletionItem> &v) {
	string o;
	for (const CompletionItem &it : v)
		o += (o.empty() ? "" : ",") + it.label;
	return o;
}

TEST(words_scan) {
	Words w;
	w.sync("foo = foo + bar_1\n_x = 1abc + 0x1f + a.b  # foo\n", 1);
	CHECK_EQ(w.count("foo"), 3); /* comments count: plain text scan */
	CHECK_EQ(w.count("bar_1"), 1);
	CHECK_EQ(w.count("_x"), 1);
	CHECK_EQ(w.count("abc"), 0); /* part of a number */
	CHECK_EQ(w.count("x1f"), 0);
	CHECK_EQ(w.count("a"), 1);
	CHECK_EQ(w.count("b"), 1);
	CHECK_EQ(w.count("1abc"), 0);
	Words u;
	u.sync("caf\xC3\xA9 x\xC3\xA9y", 1);
	CHECK_EQ(u.count("caf"), 1); /* identifiers are ASCII */
	CHECK_EQ(u.count("y"), 1);
}

TEST(words_sync_by_revision) {
	Words w;
	w.sync("alpha", 1);
	w.sync("alpha beta", 1); /* same revision: ignored */
	CHECK_EQ(w.scans(), 1);
	CHECK_EQ(w.count("beta"), 0);
	w.sync("beta", 2);
	CHECK_EQ(w.scans(), 2);
	CHECK_EQ(w.count("beta"), 1);
	CHECK_EQ(w.count("alpha"), 0); /* vanished words go */
	Words z;
	z.sync("q", 0); /* first sync always scans, even at revision 0 */
	CHECK_EQ(z.count("q"), 1);
}

TEST(words_ranking) {
	Words w;
	w.sync("zeta zeta zetabet ze zep zeq", 1); /* no opcode starts with `ze` */
	/* freq desc, length asc, name; `ze` itself excluded */
	CHECK_EQ(labels(w.query("ze", 0)), string("zeta,zep,zeq,zetabet"));
	CHECK_EQ(labels(w.query("ze", 2)), string("zeta,zep"));
	CHECK_EQ(labels(w.query("Ze", 0)), string("")); /* case-sensitive */
	CHECK_EQ(labels(w.query("zetabet", 0)), string(""));
	CHECK_EQ(labels(w.query("zz", 0)), string(""));
	/* an opcode with no occurrence ranks after document words */
	w.sync("zakinitx zakinitx", 2);
	CHECK_EQ(labels(w.query("zakini", 0)), string("zakinitx,zakinit"));
}

TEST(words_opcodes_keywords) {
	Words w;
	w.sync("", 1);
	CHECK_EQ(labels(w.query("endi", 0)), string("endif,endin")); /* endin is also an opcode */
	CHECK_EQ(labels(w.query("kthe", 0)), string("kthen"));
	CHECK_EQ(labels(w.query("zakini", 0)), string("zakinit"));
	CHECK_EQ(labels(w.query("osciliktp", 0)), string(""));
	CHECK_EQ(labels(w.query("oscilikts", 0)), string(""));
	const auto th = w.query("kthe", 0);
	CHECK_EQ(th[0].kind, 14);
	CHECK_EQ(w.query("endi", 0)[1].kind, 14); /* keyword wins over opcode */
	CHECK_EQ(w.query("zakini", 0)[0].kind, 3);
	CHECK_EQ(w.count("zakinit"), 0);
	CHECK((int)w.query("", 0).size() >= (int)csound_opcodes().size());
}

TEST(words_opcode_list) {
	const auto &v = csound_opcodes();
	CHECK(v.size() > 1000);
	CHECK(std::is_sorted(v.begin(), v.end()));
	CHECK(is_opcode("oscili"));
	CHECK(is_opcode("outs")); /* deprecated, still compiles */
	CHECK(is_opcode("chnset"));
	CHECK(!is_opcode("ifreq"));
	CHECK(!is_opcode("then"));
}

TEST(words_items) {
	Words w;
	w.sync("chnsetx 1\nchnsetx 2\nchnset 0, \"a\"\nwhile_ = 1\nwhile k1 < 2 do\n", 1);
	const auto items = w.query("chnset", 0);
	CHECK_EQ(items[0].label, string("chnsetx"));
	CHECK_EQ(items[0].kind, 1); /* document word */
	CHECK_EQ(items[1].label, string("chnseta")); /* opcodes not in the document, by length then name */
	CHECK_EQ(items[1].kind, 3);
	for (const CompletionItem &it : items) {
		CHECK_EQ(it.insert, it.label);
		CHECK_EQ(it.replace_start, -1);
		CHECK_EQ(it.replace_end, -1);
	}
	const auto wh = w.query("whi", 0);
	CHECK_EQ(labels(wh), string("while,while_"));
	CHECK_EQ(wh[0].kind, 14);
	CHECK_EQ(wh[1].kind, 1);
}
