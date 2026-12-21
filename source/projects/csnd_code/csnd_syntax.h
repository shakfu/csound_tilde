// SPDX-License-Identifier: MIT
/* csnd_syntax.h -- tree-sitter-csound analysis for `csnd_code`.
 *
 * tree-sitter-csound is a token grammar: the root's children are the tokens,
 * so there is no highlight query. Structure comes from the first keyword of
 * each line (`instr` ... `endin`, `if ... then` ... `endif`) and from the CSD
 * section tags. From those: highlight roles, bracket pairs among bracket
 * tokens, indentation, and the span to send with its csound~ selector.
 * No Max dependency. */

#pragma once

#include "mxcode/syntax/ts_syntax.h"

#include <cstdint>
#include <string>
#include <vector>

namespace csndc {

/* EvalSpan::kind: the csound~ message a span goes out as. */
enum EvalKind { EvalOrc = 0, EvalScore, EvalCsd };
const char *eval_kind_name(int kind); /* "orc", "score", "csd" */

const std::vector<std::string> &csound_keywords();
const std::vector<std::string> &csound_opcodes(); /* sorted */
bool is_opcode(const std::string &name);

class CsndSyntax : public mxc::TsSyntax {
  public:
	CsndSyntax();

	void update(const std::string &text, int revision) override;
	const std::vector<mxc::Token> &tokens(int line) override;
	mxc::BracketMatch match_bracket(int caret) const override;
	int indent_at(int caret, int tabwidth) const override;

	/* A closing bracket, or a letter that may end a closing keyword. */
	bool reindent_trigger(uint32_t cp) const override;

	/* A closer that starts the line, or the end of a closing keyword that starts
	 * it (`endin`, `endif`, `else`, ...). `fi` and `od` wait for Return: `fi`
	 * also starts `filter`. */
	int reindent_at(int caret, int tabwidth) const override;

	/* The opener's indentation if `line` closes or continues a block. */
	int reindent_leaving(int line, int tabwidth) const override;

	/* Block: the instr/opcode block under the caret, else the line. Line: the
	 * line. Neither in tag or option sections. A selection always wins. */
	mxc::EvalSpan eval_span(int caret, int sel_start, int sel_end, mxc::EvalMode mode) const override;

	bool is_csd() const { return mCsd; } /* has a <CsoundSynthesizer> tag */

  private:
	enum Kind : uint8_t {
		KOther,
		KTag,
		KPreproc,
		KMacro,
		KHeader,
		KKeyword, /* instrument, opcode, block, control and type keywords */
		KComment,
		KPfield,
		KVariable,
		KNumber,
		KString,
		KEscape, /* inside the KString before it */
		KBrace,  /* {{ ... }} */
		KBracket,
		KOperator,
		KIdentifier,
	};
	struct Leaf {
		int start, end;
		Kind kind;
	};
	enum Section : uint8_t { SecOrc, SecScore, SecOptions, SecTag, SecOther };
	enum Shape : uint8_t { Plain, Open, Middle, Close };
	struct LineInfo {
		Section section = SecOrc;
		Shape shape = Plain;
		bool block = false; /* instr/opcode, not if/while */
		int head = -1;      /* leaf index of the first non-comment token */
	};

	void collect(const void *node); /* TSNode */
	void analyse();
	int first_leaf_from(int offset) const;
	std::string leaf_text(int i) const;
	int opener_of(int line) const; /* the line `line` closes or continues, -1 = none */
	int role(int i, int line) const;

	std::vector<Kind> mSymbolKind; /* tree-sitter symbol -> Kind */
	int mAnalysed = -1;            /* parses() at the last analyse() */
	bool mCsd = false;
	std::vector<Leaf> mLeaves; /* document order */
	std::vector<LineInfo> mLines;
	std::vector<std::vector<mxc::Token>> mLineTokens;
	std::vector<bool> mLineValid;
};

} // namespace csndc
