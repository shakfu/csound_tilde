// SPDX-License-Identifier: MIT
/* syntax_test.cpp -- CsndSyntax: highlight roles, brackets, indentation, spans. */

#include "test.h"

#include "csnd_syntax.h"

#include "mxcode/core/palette.h"

using namespace csndc;
using namespace mxc;
using std::string;

namespace {

int rev = 0;

/* Role of the token covering the first occurrence of `needle` (after `from`). */
string role(CsndSyntax &s, const string &text, const string &needle, size_t from = 0) {
	s.update(text, ++rev);
	const size_t at = text.find(needle, from);
	if (at == string::npos)
		return "<missing>";
	int line = 0, ls = 0;
	for (size_t i = 0; i < at; ++i)
		if (text[i] == '\n') {
			++line;
			ls = (int)i + 1;
		}
	const int col = (int)at - ls;
	for (const Token &t : s.tokens(line))
		if (t.col <= col && col < t.col + t.length) {
			/* the whole needle must sit in one token */
			if (col + (int)needle.size() > t.col + t.length)
				return string("<split>") + role_name(t.role);
			return role_name(t.role);
		}
	return "<none>";
}

string span_text(const string &doc, const EvalSpan &e) {
	return e.has_value() ? doc.substr((size_t)e.start, (size_t)(e.end - e.start)) : string("<none>");
}

const string kCsd = "<CsoundSynthesizer>\n"
					"<CsOptions>\n"
					"-odac\n"
					"</CsOptions>\n"
					"<CsInstruments>\n"
					"sr = 48000\n"
					"instr 1\n"
					"  a1 oscili 0.5, p4\n"
					"  outs a1, a1\n"
					"endin\n"
					"\n"
					"giTab ftgen 0, 0, 1024, 10, 1\n"
					"</CsInstruments>\n"
					"<CsScore>\n"
					"i1 0 1 440\n"
					"</CsScore>\n"
					"</CsoundSynthesizer>\n";

} // namespace

TEST(syntax_tokens_cover_lines) {
	CsndSyntax s;
	const string text = "instr 1\n\n  ; note\n  a1 oscili 0.5, 440 // x\nendin";
	s.update(text, 1);
	CHECK(!s.has_error());
	int start = 0;
	for (int line = 0; line < s.line_count(); ++line) {
		const size_t nl = text.find('\n', (size_t)start);
		const int len = (int)(nl == string::npos ? text.size() : nl) - start;
		int col = 0;
		for (const Token &t : s.tokens(line)) {
			CHECK_EQ(t.col, col);
			col += t.length;
		}
		CHECK_EQ(col, len);
		start += len + 1;
	}
}

TEST(syntax_roles) {
	CsndSyntax s;
	const string a = "instr Synth\n  kenv linseg 0, p3, 1\n  aout oscili kenv * 0dbfs, p4\n  outs aout, aout\nendin";
	CHECK_EQ(role(s, a, "instr"), string("keyword"));
	CHECK_EQ(role(s, a, "Synth"), string("function")); /* a definition name, though it lexes as an S-variable */
	CHECK_EQ(role(s, a, "kenv"), string("type"));
	CHECK_EQ(role(s, a, "linseg"), string("function"));
	CHECK_EQ(role(s, a, "p3"), string("special"));
	CHECK_EQ(role(s, a, "0,"), string("<split>number"));
	CHECK_EQ(role(s, a, ","), string("operator"));
	CHECK_EQ(role(s, a, "*"), string("operator"));
	CHECK_EQ(role(s, a, "0dbfs"), string("builtin"));
	CHECK_EQ(role(s, a, "outs"), string("function")); /* deprecated, still an opcode */
	CHECK_EQ(role(s, a, "endin"), string("keyword"));

	/* Opcodes that look like variables: the opcode list decides. */
	const string v = "ain inch 1\nifn ftgen 0, 0, 8, 2, 0\nS1 = \"x\"";
	CHECK_EQ(role(s, v, "ain"), string("type"));
	CHECK_EQ(role(s, v, "inch"), string("function"));
	CHECK_EQ(role(s, v, "ftgen"), string("function"));
	CHECK_EQ(role(s, v, "ifn"), string("type"));
	CHECK_EQ(role(s, v, "S1"), string("type"));

	const string u = "opcode Gain, a, ak\n  ain, kg xin\nendop\ninstr 1, Bass\nendin";
	CHECK_EQ(role(s, u, "Gain"), string("function"));
	CHECK_EQ(role(s, u, "ak"), string("type")); /* type specs: plain lexing */
	CHECK_EQ(role(s, u, "xin"), string("keyword"));
	CHECK_EQ(role(s, u, "Bass"), string("function")); /* every instr name */

	const string c = "if kx > 0 then\n  kx = 1\nelseif kx < 0 kthen\nendif\nwhile k1 < 2 do\nod";
	for (const char *k : {"if", "then", "elseif", "kthen", "endif", "while", "do", "od"})
		CHECK_EQ(role(s, c, k), string("keyword"));

	const string d = "#define FOO #1#\nk1 = $FOO.\n#include \"a.udo\"";
	CHECK_EQ(role(s, d, "#define"), string("meta"));
	CHECK_EQ(role(s, d, "$FOO."), string("meta"));
	CHECK_EQ(role(s, d, "#include"), string("meta"));
	CHECK_EQ(role(s, d, "\"a.udo\""), string("string"));

	const string k = "S1 = \"a ; b \\\"q\\\"\" ; c\n/* d */ k1 = 2 // e";
	CHECK_EQ(role(s, k, "\"a ; b "), string("string")); /* not a comment */
	CHECK_EQ(role(s, k, "\\\""), string("escape"));
	CHECK_EQ(role(s, k, "; c"), string("comment"));
	CHECK_EQ(role(s, k, "/* d */"), string("comment"));
	CHECK_EQ(role(s, k, "// e"), string("comment"));

	const string b = "S1 = {{ multi\nline }}\nk1[] fillarray 1, 2";
	CHECK_EQ(role(s, b, "{{ multi"), string("string"));
	CHECK_EQ(role(s, b, "line }}"), string("string"));
	CHECK_EQ(role(s, b, "["), string("bracket"));

	const string n = "i1 = 1.5e3\ni2 = .5\ni3 = 0x1f";
	CHECK_EQ(role(s, n, "1.5e3"), string("number"));
	CHECK_EQ(role(s, n, ".5"), string("number"));
	CHECK_EQ(role(s, n, "0x1f"), string("number"));
}

TEST(syntax_csd_sections) {
	CsndSyntax s;
	s.update(kCsd, ++rev);
	CHECK(s.is_csd());
	CHECK_EQ(role(s, kCsd, "<CsInstruments>"), string("meta"));
	CHECK_EQ(role(s, kCsd, "sr"), string("builtin"));
	/* Score: the statement letter is a keyword; the rest is not orchestra code. */
	CHECK_EQ(role(s, kCsd, "i1 0"), string("<split>keyword"));
	CHECK_EQ(role(s, kCsd, "440"), string("number"));
	s.update("instr 1\nendin\n", ++rev);
	CHECK(!s.is_csd());
}

TEST(syntax_incremental) {
	CsndSyntax s;
	s.update("k1 = 1", 1);
	CHECK_EQ(s.parses(), 1);
	s.update("k1 = 1", 1); /* same revision */
	CHECK_EQ(s.parses(), 1);
	s.update("k1 oscili 1", 2);
	CHECK_EQ(s.parses(), 2);
	CHECK_EQ(s.text(), string("k1 oscili 1"));
	string out;
	for (const Token &t : s.tokens(0))
		out += role_name(t.role) + string(1, ' ');
	CHECK(out.find("function") != string::npos);
}

TEST(syntax_brackets) {
	CsndSyntax s;
	const string a = "k1 = foo(k2[1])";
	s.update(a, ++rev);
	BracketMatch m = s.match_bracket(8); /* before ( */
	CHECK_EQ(m.first, 8);
	CHECK_EQ(m.second, 14);
	m = s.match_bracket(14); /* after ] */
	CHECK_EQ(m.first, 11);
	CHECK_EQ(m.second, 13);
	m = s.match_bracket(15); /* after ) */
	CHECK_EQ(m.first, 8);
	CHECK_EQ(m.second, 14);
	CHECK(!s.match_bracket(1).valid());

	const string q = "S1 = \"(\" ; (\nk1 = ( 1 )";
	s.update(q, ++rev);
	CHECK(!s.match_bracket(6).valid());  /* inside a string */
	CHECK(!s.match_bracket(11).valid()); /* inside a comment */
	m = s.match_bracket(18);
	CHECK_EQ(m.first, 18);
	CHECK_EQ(m.second, 22);
}

TEST(syntax_indent) {
	CsndSyntax s;
	auto at_end = [&](const string &t) {
		s.update(t, ++rev);
		return s.indent_at((int)t.size(), 4);
	};
	CHECK_EQ(at_end("instr 1"), 4);
	CHECK_EQ(at_end("opcode Foo, a, a"), 4);
	CHECK_EQ(at_end("instr 1\n    a1 oscili 1, 440"), 4);
	CHECK_EQ(at_end("instr 1\n    if k1 > 0 then"), 8);
	CHECK_EQ(at_end("instr 1\n    if k1 > 0 goto skip"), 4); /* no then: not a block */
	CHECK_EQ(at_end("    else"), 8);
	CHECK_EQ(at_end("while k1 < 4 do"), 4);
	CHECK_EQ(at_end("instr 1\n    a1 oscili 1, 440\nendin"), 0);
	CHECK_EQ(at_end("k1 = foo(a,"), 9); /* aligned with the first argument */
	CHECK_EQ(at_end("  k1 = foo("), 6);  /* nothing after (: one level in */
	CHECK_EQ(at_end("    "), 4);         /* blank: kept */
	CHECK_EQ(at_end("k1 = 1 ; instr"), 0); /* comments do not open */
	CHECK_EQ(at_end("<CsScore>\ninstr"), 0);  /* score lines have no blocks */
}

TEST(syntax_reindent) {
	CsndSyntax s;
	string t = "instr 1\n    a1 oscili 1, 440\n    endin";
	s.update(t, ++rev);
	CHECK_EQ(s.reindent_at((int)t.size(), 4), 0);
	t = "instr 1\n  if k1 > 0 then\n    k2 = 1\n    else";
	s.update(t, ++rev);
	CHECK_EQ(s.reindent_at((int)t.size(), 4), 2);
	t = "instr 1\n  if k1 > 0 then\n    if k2 > 0 then\n    endif\n    endif";
	s.update(t, ++rev);
	CHECK_EQ(s.reindent_at((int)t.size(), 4), 2); /* the outer if */
	t = "instr 1\nendin";
	s.update(t, ++rev);
	CHECK_EQ(s.reindent_at((int)t.size(), 4), -1); /* already right */
	t = "instr 1\n  if k1 > 0 then\n    k2 = 1\n    fi";
	s.update(t, ++rev);
	CHECK_EQ(s.reindent_at((int)t.size(), 4), -1); /* `fi` waits for Return: also starts `filter` */
	CHECK_EQ(s.reindent_leaving(3, 4), 2);
	t = "instr 1\n    a1 oscili 1, 440 ; endin";
	s.update(t, ++rev);
	CHECK_EQ(s.reindent_at((int)t.size(), 4), -1); /* not the head of its line */
	t = "k1 = foo(1,\n         2\n    )";
	s.update(t, ++rev);
	CHECK_EQ(s.reindent_at((int)t.size(), 4), 0);
}

TEST(syntax_eval_span_orc) {
	CsndSyntax s;
	const string doc = "giA = 1\ninstr 1\n  a1 oscili 1, 440\n  outs a1, a1\nendin\n\ninstr 2\nendin";
	s.update(doc, ++rev);
	EvalSpan e = s.eval_span(0, 0, 0, EvalModeDocument);
	CHECK_EQ(span_text(doc, e), doc);
	CHECK(e.kind == EvalOrc);

	e = s.eval_span(0, 8, 15, EvalModeDocument); /* selection wins */
	CHECK_EQ(span_text(doc, e), string("instr 1"));

	const string block = "instr 1\n  a1 oscili 1, 440\n  outs a1, a1\nendin";
	for (const char *at : {"instr 1", "oscili", "outs", "endin"}) {
		e = s.eval_span((int)doc.find(at), 0, 0, EvalModeBlock);
		CHECK_EQ(span_text(doc, e), block);
		CHECK(e.kind == EvalOrc);
	}
	e = s.eval_span(0, 0, 0, EvalModeBlock); /* global code: the line */
	CHECK_EQ(span_text(doc, e), string("giA = 1"));
	e = s.eval_span((int)doc.find("\n\n") + 1, 0, 0, EvalModeBlock);
	CHECK(!e.has_value()); /* blank line between blocks */
	e = s.eval_span((int)doc.size(), 0, 0, EvalModeBlock);
	CHECK_EQ(span_text(doc, e), string("instr 2\nendin"));

	const string open = "instr 1\n  a1 oscili 1, 440\n";
	s.update(open, ++rev);
	e = s.eval_span((int)open.find("oscili"), 0, 0, EvalModeBlock);
	CHECK_EQ(span_text(open, e), string("instr 1\n  a1 oscili 1, 440")); /* no endin: to the end */

	s.update("", ++rev);
	CHECK(!s.eval_span(0, 0, 0, EvalModeDocument).has_value());
}

TEST(syntax_eval_span_csd) {
	CsndSyntax s;
	s.update(kCsd, ++rev);
	EvalSpan e = s.eval_span(0, 0, 0, EvalModeDocument);
	CHECK(e.kind == EvalCsd);
	CHECK_EQ(span_text(kCsd, e), kCsd);

	e = s.eval_span((int)kCsd.find("oscili"), 0, 0, EvalModeBlock);
	CHECK(e.kind == EvalOrc);
	CHECK_EQ(span_text(kCsd, e), string("instr 1\n  a1 oscili 0.5, p4\n  outs a1, a1\nendin"));

	e = s.eval_span((int)kCsd.find("giTab"), 0, 0, EvalModeBlock);
	CHECK_EQ(span_text(kCsd, e), string("giTab ftgen 0, 0, 1024, 10, 1"));

	e = s.eval_span((int)kCsd.find("i1 0"), 0, 0, EvalModeBlock);
	CHECK(e.kind == EvalScore);
	CHECK_EQ(span_text(kCsd, e), string("i1 0 1 440"));

	const int sel = (int)kCsd.find("i1 0");
	e = s.eval_span(sel, sel, sel + 10, EvalModeBlock);
	CHECK(e.kind == EvalScore);

	for (const char *at : {"-odac", "<CsScore>", "</CsoundSynthesizer>"})
		CHECK(!s.eval_span((int)kCsd.find(at), 0, 0, EvalModeBlock).has_value());

	CHECK_EQ(string(eval_kind_name(EvalOrc)), string("orc"));
	CHECK_EQ(string(eval_kind_name(EvalScore)), string("score"));
	CHECK_EQ(string(eval_kind_name(EvalCsd)), string("csd"));
}

TEST(syntax_eval_span_line) {
	CsndSyntax s;
	const string doc = "instr 1\n  a1 oscili 1, 440\nendin";
	s.update(doc, ++rev);
	EvalSpan e = s.eval_span((int)doc.find("oscili"), 0, 0, EvalModeLine);
	CHECK_EQ(span_text(doc, e), string("  a1 oscili 1, 440")); /* the line, not the block */
	CHECK(e.kind == EvalOrc);
	s.update(kCsd, ++rev);
	e = s.eval_span((int)kCsd.find("i1 0"), 0, 0, EvalModeLine);
	CHECK(e.kind == EvalScore);
	CHECK(!s.eval_span((int)kCsd.find("-odac"), 0, 0, EvalModeLine).has_value());
}

TEST(syntax_reindent_trigger) {
	CsndSyntax s;
	for (char c : {')', ']', '}', 'n', 'f', '_', '1'})
		CHECK(s.reindent_trigger((uint32_t)c));
	for (char c : {' ', '(', ',', ';'})
		CHECK(!s.reindent_trigger((uint32_t)c));
}

TEST(syntax_errors) {
	CsndSyntax s;
	s.update(kCsd, ++rev);
	CHECK(!s.has_error());
	CHECK(s.errors().empty()); /* a valid CSD draws no marks */
}
