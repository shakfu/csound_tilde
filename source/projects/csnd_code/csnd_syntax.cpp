// SPDX-License-Identifier: MIT
/* csnd_syntax.cpp -- see csnd_syntax.h. */

#include "csnd_syntax.h"

#include "mxcode/core/palette.h"

#include <tree_sitter/api.h>

#include <algorithm>
#include <cstring>
#include <initializer_list>

extern "C" const TSLanguage *tree_sitter_csound(void);

using namespace mxc;

namespace csndc {

const char *eval_kind_name(int kind) {
	switch (kind) {
	case EvalScore: return "score";
	case EvalCsd: return "csd";
	default: return "orc";
	}
}

const std::vector<std::string> &csound_keywords() {
	static const std::vector<std::string> v = {
		"cigoto", "do", "else", "elseif", "endif", "endin", "endop", "endstruct", "enduntil", "endwhile",
		"fi", "goto", "if", "igoto", "init", "instr", "ithen", "kgoto", "kthen", "ksmps", "nchnls",
		"nchnls_i", "od", "opcode", "sr", "struct", "then", "tigoto", "until", "while", "xin", "xout",
		"0dbfs", "A4"};
	return v;
}

/* Sorted (ASCII). Generated from Csound 7 by csound_tilde's gen_csound_opcodes.py. */
const std::vector<std::string> &csound_opcodes() {
	static const std::vector<std::string> v = {
#include "vocab/csound_opcodes.inc"
	};
	return v;
}

bool is_opcode(const std::string &name) {
	const std::vector<std::string> &v = csound_opcodes();
	return std::binary_search(v.begin(), v.end(), name);
}

/* --- parsing and analysis ------------------------------------------------- */

CsndSyntax::CsndSyntax() : TsSyntax(tree_sitter_csound(), nullptr) {
	const TSLanguage *lang = tree_sitter_csound();
	static const struct {
		const char *name;
		Kind kind;
	} kNames[] = {
		{"xml_tag", KTag},
		{"preproc", KPreproc},
		{"macro", KMacro},
		{"header_var", KHeader},
		{"instrument_keyword", KKeyword},
		{"opcode_keyword", KKeyword},
		{"block_keyword", KKeyword},
		{"control_keyword", KKeyword},
		{"type_keyword", KKeyword},
		{"comment", KComment},
		{"block_comment", KComment},
		{"pfield", KPfield},
		{"variable", KVariable},
		{"number", KNumber},
		{"string", KString},
		{"escape_sequence", KEscape},
		{"brace_string", KBrace},
		{"bracket", KBracket},
		{"operator", KOperator},
		{"identifier", KIdentifier},
	};
	const uint32_t n = ts_language_symbol_count(lang);
	mSymbolKind.assign(n, KOther);
	for (uint32_t s = 0; s < n; ++s) {
		if (ts_language_symbol_type(lang, (TSSymbol)s) != TSSymbolTypeRegular)
			continue;
		const char *name = ts_language_symbol_name(lang, (TSSymbol)s);
		for (const auto &e : kNames)
			if (!std::strcmp(name, e.name))
				mSymbolKind[s] = e.kind;
	}
	analyse();
}

void CsndSyntax::update(const std::string &text, int revision) {
	TsSyntax::update(text, revision);
	if (mAnalysed != parses())
		analyse();
}

/* Known tokens become leaves; anything else (an ERROR node) is walked into. */
void CsndSyntax::collect(const void *p) {
	const TSNode node = *(const TSNode *)p;
	const uint32_t count = ts_node_child_count(node);
	for (uint32_t i = 0; i < count; ++i) {
		const TSNode c = ts_node_child(node, i);
		const int a = (int)ts_node_start_byte(c), b = (int)ts_node_end_byte(c);
		const TSSymbol sym = ts_node_symbol(c);
		const Kind k = sym < mSymbolKind.size() && ts_node_is_named(c) ? mSymbolKind[sym] : KOther;
		if (k != KOther) {
			mLeaves.push_back(Leaf{a, b, k});
			if (k == KString)
				for (uint32_t j = 0; j < ts_node_child_count(c); ++j) {
					const TSNode e = ts_node_child(c, j);
					const TSSymbol es = ts_node_symbol(e);
					if (es < mSymbolKind.size() && mSymbolKind[es] == KEscape)
						mLeaves.push_back(Leaf{(int)ts_node_start_byte(e), (int)ts_node_end_byte(e), KEscape});
				}
		} else if (ts_node_child_count(c) > 0) {
			collect(&c);
		} else if (b > a && mText.find_first_not_of(" \t\r\n", (size_t)a) < (size_t)b) {
			mLeaves.push_back(Leaf{a, b, KOther});
		}
	}
}

static bool one_of(const std::string &s, std::initializer_list<const char *> words) {
	for (const char *w : words)
		if (s == w)
			return true;
	return false;
}

void CsndSyntax::analyse() {
	mAnalysed = parses();
	mLeaves.clear();
	if (tree()) {
		const TSNode root = ts_tree_root_node(tree());
		collect(&root);
	}
	mCsd = false;
	for (size_t i = 0; i < mLeaves.size() && !mCsd; ++i)
		mCsd = mLeaves[i].kind == KTag && leaf_text((int)i) == "<CsoundSynthesizer>";

	mLineTokens.assign(mLineStarts.size(), std::vector<Token>());
	mLineValid.assign(mLineStarts.size(), false);
	mLines.assign(mLineStarts.size(), LineInfo());
	Section state = mCsd ? SecOther : SecOrc;
	size_t k = 0;
	for (int line = 0; line < line_count(); ++line) {
		LineInfo &L = mLines[(size_t)line];
		L.section = state;
		const int next = line + 1 < line_count() ? line_start(line + 1) : (int)mText.size() + 1;
		bool then = false, doo = false;
		for (; k < mLeaves.size() && mLeaves[k].start < next; ++k) {
			const Leaf &f = mLeaves[k];
			if (f.kind == KTag) {
				const std::string t = leaf_text((int)k);
				L.section = SecTag;
				state = t == "<CsInstruments>" ? SecOrc
						: t == "<CsScore>"     ? SecScore
						: t == "<CsOptions>"   ? SecOptions
											   : SecOther;
			}
			if (f.kind == KComment || f.kind == KEscape)
				continue;
			if (L.head < 0)
				L.head = (int)k;
			if (f.kind == KKeyword) {
				const std::string t = leaf_text((int)k);
				then = then || one_of(t, {"then", "ithen", "kthen"});
				doo = doo || t == "do";
			}
		}
		if (L.section != SecOrc || L.head < 0 || mLeaves[(size_t)L.head].kind != KKeyword)
			continue;
		const std::string h = leaf_text(L.head);
		if (one_of(h, {"instr", "opcode"}))
			L.shape = Open, L.block = true;
		else if (one_of(h, {"endin", "endop"}))
			L.shape = Close, L.block = true;
		else if (h == "if" && then)
			L.shape = Open;
		else if ((h == "while" || h == "until") && doo)
			L.shape = Open;
		else if (one_of(h, {"else", "elseif"}))
			L.shape = Middle;
		else if (one_of(h, {"endif", "fi", "od", "enduntil", "endwhile"}))
			L.shape = Close;
	}
}

std::string CsndSyntax::leaf_text(int i) const {
	const Leaf &f = mLeaves[(size_t)i];
	return mText.substr((size_t)f.start, (size_t)(f.end - f.start));
}

/* First leaf ending after `offset`, or mLeaves.size(). */
int CsndSyntax::first_leaf_from(int offset) const {
	auto it = std::lower_bound(mLeaves.begin(), mLeaves.end(), offset,
							   [](const Leaf &f, int off) { return f.start < off; });
	int i = (int)(it - mLeaves.begin());
	if (i > 0 && mLeaves[(size_t)i - 1].end > offset)
		--i; /* a multi-line comment or {{ string }} that began earlier */
	return i;
}

/* --- highlight ------------------------------------------------------------ */

int CsndSyntax::role(int i, int line) const {
	const Leaf &f = mLeaves[(size_t)i];
	const LineInfo &L = mLines[(size_t)line];
	switch (f.kind) {
	case KTag:
	case KPreproc:
	case KMacro: return RoleMeta;
	case KHeader: return RoleBuiltin;
	case KKeyword: return RoleKeyword;
	case KComment: return RoleComment;
	case KPfield: return RoleSpecial;
	case KNumber: return RoleNumber;
	case KString:
	case KBrace: return RoleString;
	case KEscape: return RoleEscape;
	case KBracket: return RoleBracket;
	case KOperator: return RoleOperator;
	case KVariable:
	case KIdentifier:
		if (L.section == SecScore)
			return i == L.head ? RoleKeyword : RoleText; /* i, f, e, t, ... */
		if (L.block && L.shape == Open && i > L.head) {
			/* instr names, all of them; opcode name, then its type specs */
			const bool instr = mText.compare((size_t)mLeaves[(size_t)L.head].start, 5, "instr") == 0;
			if (instr || i == L.head + 1)
				return RoleFunction;
		}
		if (is_opcode(leaf_text(i)))
			return RoleFunction;
		return f.kind == KVariable ? RoleType : RoleText;
	default: return RoleText;
	}
}

const std::vector<Token> &CsndSyntax::tokens(int line) {
	static const std::vector<Token> kEmpty;
	if (line < 0 || line >= (int)mLines.size())
		return kEmpty;
	if (mLineValid[(size_t)line])
		return mLineTokens[(size_t)line];

	const int ls = line_start(line), le = line_end(line);
	std::vector<Token> &out = mLineTokens[(size_t)line];
	out.clear();
	mLineValid[(size_t)line] = true;
	if (le <= ls)
		return out;

	/* Later leaves overwrite: an escape follows its string. */
	std::vector<unsigned char> roles((size_t)(le - ls), (unsigned char)RoleText);
	for (int i = first_leaf_from(ls); i < (int)mLeaves.size() && mLeaves[(size_t)i].start < le; ++i) {
		const Leaf &f = mLeaves[(size_t)i];
		const int a = std::max(f.start, ls), b = std::min(f.end, le);
		if (a < b)
			std::fill(roles.begin() + (a - ls), roles.begin() + (b - ls), (unsigned char)role(i, line));
	}
	const int n = le - ls;
	for (int i = 0; i < n;) {
		int j = i + 1;
		while (j < n && roles[(size_t)j] == roles[(size_t)i])
			++j;
		out.push_back(Token{i, j - i, roles[(size_t)i]});
		i = j;
	}
	return out;
}

/* --- brackets ------------------------------------------------------------- */

static char partner_of(char c) {
	switch (c) {
	case '(': return ')';
	case '[': return ']';
	case '{': return '}';
	case ')': return '(';
	case ']': return '[';
	case '}': return '{';
	}
	return 0;
}

static bool is_opener(char c) { return c == '(' || c == '[' || c == '{'; }

/* Bracket leaves are named tokens, which TsSyntax::match_bracket skips. */
BracketMatch CsndSyntax::match_bracket(int caret) const {
	BracketMatch r;
	auto bracket_at = [&](int off) {
		auto it = std::lower_bound(mLeaves.begin(), mLeaves.end(), off,
								   [](const Leaf &f, int o) { return f.start < o; });
		return it != mLeaves.end() && it->start == off && it->kind == KBracket ? (int)(it - mLeaves.begin()) : -1;
	};
	const int len = (int)mText.size();
	int self = -1;
	if (caret >= 0 && caret < len && is_opener(mText[(size_t)caret]))
		self = bracket_at(caret);
	if (self < 0 && caret > 0 && caret <= len && partner_of(mText[(size_t)caret - 1]) &&
		!is_opener(mText[(size_t)caret - 1]))
		self = bracket_at(caret - 1);
	if (self < 0)
		return r;

	const char c = mText[(size_t)mLeaves[(size_t)self].start];
	const char want = partner_of(c);
	const int step = is_opener(c) ? 1 : -1;
	int depth = 0;
	for (int i = self + step; i >= 0 && i < (int)mLeaves.size(); i += step) {
		if (mLeaves[(size_t)i].kind != KBracket)
			continue;
		const char t = mText[(size_t)mLeaves[(size_t)i].start];
		if (t == c)
			++depth;
		else if (t == want && depth-- == 0) {
			r.first = std::min(mLeaves[(size_t)self].start, mLeaves[(size_t)i].start);
			r.second = std::max(mLeaves[(size_t)self].start, mLeaves[(size_t)i].start);
			return r;
		}
	}
	return r;
}

/* --- indentation ---------------------------------------------------------- */

int CsndSyntax::indent_at(int caret, int tab) const {
	caret = std::max(0, std::min(caret, (int)mText.size()));
	const int line = line_of(caret);
	const int ls = line_start(line);
	const int own = std::min(line_indent(line), caret - ls);
	if (own == caret - ls)
		return own; /* blank up to the caret: keep the indentation */

	struct Pending {
		int row;
		int follow; /* column of the first token after it on its row, -1 = none */
	};
	std::vector<Pending> stack;
	for (const Leaf &f : mLeaves) {
		if (f.start >= caret)
			break;
		if (f.end > caret) {
			if (f.kind == KComment || f.kind == KBrace || f.kind == KString)
				return own; /* inside a block comment or string */
			break;
		}
		if (f.kind == KComment || f.kind == KEscape)
			continue;
		const int row = line_of(f.start);
		if (!stack.empty() && stack.back().follow < 0 && stack.back().row == row)
			stack.back().follow = f.start - line_start(row);
		if (f.kind != KBracket)
			continue;
		if (is_opener(mText[(size_t)f.start]))
			stack.push_back(Pending{row, -1});
		else if (!stack.empty())
			stack.pop_back();
	}
	if (!stack.empty()) {
		const Pending &o = stack.back();
		return o.follow < 0 ? line_indent(o.row) + tab : o.follow; /* align with the first argument */
	}
	const Shape s = mLines[(size_t)line].shape;
	return line_indent(line) + (s == Open || s == Middle ? tab : 0);
}

/* The Open line that `line` (a Close or Middle line) closes or continues.
 * endin/endop count instr/opcode lines only; endif, else, od, ... count
 * control lines and stop at an instr/opcode boundary. */
int CsndSyntax::opener_of(int line) const {
	const LineInfo &me = mLines[(size_t)line];
	if (me.shape != Close && me.shape != Middle)
		return -1;
	int depth = 0;
	for (int l = line - 1; l >= 0; --l) {
		const LineInfo &L = mLines[(size_t)l];
		if (L.section != SecOrc)
			return -1;
		if (L.block != me.block) {
			if (L.block && L.shape != Plain)
				return -1;
			continue;
		}
		if (L.shape == Close)
			++depth;
		else if (L.shape == Open && depth-- == 0)
			return l;
	}
	return -1;
}

int CsndSyntax::reindent_leaving(int line, int) const {
	if (line < 0 || line >= (int)mLines.size())
		return -1;
	const int o = opener_of(line);
	if (o < 0)
		return -1;
	const int want = line_indent(o);
	return want != line_indent(line) ? want : -1;
}

static bool is_word(uint32_t c) {
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

bool CsndSyntax::reindent_trigger(uint32_t c) const { return c == ')' || c == ']' || c == '}' || is_word(c); }

int CsndSyntax::reindent_at(int caret, int tab) const {
	if (caret <= 0 || caret > (int)mText.size())
		return -1;
	const char c = mText[(size_t)caret - 1];
	const int line = line_of(caret - 1);
	const int cur = line_indent(line);
	if (c == ')' || c == ']' || c == '}') {
		if (line_start(line) + cur != caret - 1)
			return -1; /* the closer is not the first thing on the line */
		const BracketMatch m = match_bracket(caret);
		if (!m.valid())
			return -1;
		const int want = line_indent(line_of(m.first));
		return want != cur ? want : -1;
	}
	const int head = mLines[(size_t)line].head;
	if (head < 0 || mLeaves[(size_t)head].end != caret)
		return -1;
	if (!one_of(leaf_text(head), {"endin", "endop", "endif", "else", "elseif", "enduntil", "endwhile"}))
		return -1;
	return reindent_leaving(line, tab);
}

/* --- evaluation span ------------------------------------------------------ */

EvalSpan CsndSyntax::eval_span(int caret, int sel_start, int sel_end, EvalMode mode) const {
	EvalSpan s;
	const int len = (int)mText.size();
	if (sel_start >= 0 && sel_end > sel_start) {
		s.start = std::min(sel_start, len);
		s.end = std::min(sel_end, len);
		const std::string body = mText.substr((size_t)s.start, (size_t)(s.end - s.start));
		if (body.find("<CsoundSynthesizer>") != std::string::npos)
			s.kind = EvalCsd;
		else if (mLines[(size_t)line_of(s.start)].section == SecScore)
			s.kind = EvalScore;
		return s;
	}
	if (mode == EvalModeDocument) {
		if (len > 0) {
			s.start = 0;
			s.end = len;
			s.kind = mCsd ? EvalCsd : EvalOrc;
		}
		return s;
	}

	caret = std::max(0, std::min(caret, len));
	const int line = line_of(caret);
	const Section sec = mLines[(size_t)line].section;
	if (sec != SecOrc && sec != SecScore)
		return s; /* tags, options, license, ... */

	int first = line, last = line;
	if (sec == SecOrc && mode == EvalModeBlock) {
		/* The instr/opcode block around the caret: no endin/endop between it and the caret line. */
		int o = -1;
		for (int l = line; l >= 0; --l) {
			const LineInfo &L = mLines[(size_t)l];
			if (L.section != SecOrc || (L.block && L.shape == Close && l != line))
				break;
			if (L.block && L.shape == Open) {
				o = l;
				break;
			}
		}
		if (o >= 0) {
			first = o;
			for (last = o + 1; last < line_count(); ++last) {
				const LineInfo &L = mLines[(size_t)last];
				if (L.section != SecOrc || (L.block && L.shape == Open)) {
					--last; /* no endin: up to the next block or the section end */
					break;
				}
				if (L.block && L.shape == Close)
					break;
			}
			last = std::max(line, std::min(last, line_count() - 1));
			while (last > line && line_indent(last) == line_end(last) - line_start(last))
				--last; /* trailing blank lines */
		}
	}
	const int a = line_start(first), b = line_end(last);
	if (mText.find_first_not_of(" \t\r\n", (size_t)a) >= (size_t)b)
		return s; /* blank */
	s.start = a;
	s.end = b;
	s.kind = sec == SecScore ? EvalScore : EvalOrc;
	return s;
}

} // namespace csndc
