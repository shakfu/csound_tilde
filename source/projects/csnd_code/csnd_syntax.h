// SPDX-License-Identifier: MIT
/* csnd_syntax.h -- tree-sitter-csound analysis for `csnd_code`.
 *
 * One `Syntax` holds a copy of the document and its parse tree. `update()`
 * reparses incrementally: the edit is recovered as the changed span between
 * the old and new text (common prefix and suffix).
 *
 * tree-sitter-csound is a token grammar: the root's children are the tokens.
 * Structure comes from the first keyword of each line (`instr` ... `endin`,
 * `if ... then` ... `endif`) and from the CSD section tags. From those:
 *
 *   - per-line highlight tokens (cached per line per revision),
 *   - bracket pairs (bracket tokens only, so none inside strings or comments),
 *   - the indentation of a new line, and of a line that closes a block,
 *   - the span a key sends to csound~, and whether it is `orc`, `score` or `csd`.
 *
 * Offsets are UTF-8 bytes, the same unit as `Editor`. No Max dependency.
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct TSParser;
struct TSTree;

namespace csc {

/* Highlight roles. Each maps to one color attribute of the object. */
enum TokenType {
	Default = 0,
	Keyword,   /* instr, endin, if, then, ...; the statement letter of a score line */
	Builtin,   /* sr, ksmps, nchnls, 0dbfs, A4 */
	Function,  /* known opcodes */
	Variable,  /* ivar, kvar, aout, Sname, gkx, ... */
	Directive, /* CSD tags, #define, #include, $MACRO */
	String,
	Escape,
	Number,
	Pfield, /* p1, p2, ... */
	Comment,
	Bracket,
	Operator,
	TokenTypeCount
};

const char *token_type_name(TokenType t);

/* Line-relative token. The tokens of a line cover it with no gaps. */
struct Token {
	int col;    /* byte offset inside the line */
	int length; /* bytes */
	TokenType type;
};

/* Byte offsets of the two bracket characters. */
struct BracketMatch {
	int first = -1;
	int second = -1;
	bool valid() const { return first >= 0 && second >= 0; }
};

enum EvalMode {
	EvalModeBlock = 0,   /* instr/opcode block under the caret, else the line */
	EvalModeDocument = 1 /* everything */
};

/* The csound~ message a span goes out as. */
enum class EvalKind { Orc, Score, Csd };
const char *eval_kind_name(EvalKind k); /* "orc", "score", "csd" */

struct EvalSpan {
	int start = -1; /* byte, inclusive */
	int end = -1;   /* byte, exclusive */
	EvalKind kind = EvalKind::Orc;
	bool has_value() const { return start >= 0 && end > start; }
};

class Syntax {
  public:
	Syntax();
	~Syntax();
	Syntax(const Syntax &) = delete;
	Syntax &operator=(const Syntax &) = delete;

	/* Brings the tree up to date. A no-op when `revision` is unchanged. */
	void update(const std::string &text, int revision);

	const std::string &text() const { return mText; }
	int line_count() const { return (int)mLineStarts.size(); }
	bool is_csd() const { return mCsd; } /* has a <CsoundSynthesizer> tag */

	/* Tokens of `line`, cached until the next revision. */
	const std::vector<Token> &tokens(int line);

	/* Partner of the bracket after the caret (an opener) or before it (a closer). */
	BracketMatch match_bracket(int caret) const;

	/* Spaces for a new line inserted at `caret`. */
	int indent_at(int caret, int tabwidth) const;

	/* New indentation for the line of `caret` after a character was typed at
	 * `caret - 1`: a closing bracket that starts the line, or the end of a
	 * closing keyword that starts it (`endin`, `endif`, `else`, ...); -1 = leave it.
	 * `fi` and `od` wait for line_reindent: `fi` also starts `filter`. */
	int reindent_at(int caret, int tabwidth) const;

	/* Indentation `line` should have if it closes or continues a block; -1 = leave it. */
	int line_reindent(int line, int tabwidth) const;

	/* What to send. A selection (`sel_start < sel_end`) always wins. */
	EvalSpan eval_span(int caret, int sel_start, int sel_end, EvalMode mode) const;

	/* Test instrumentation. */
	int parses() const { return mParses; }
	bool has_error() const;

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
		KindCount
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
	void line_index();
	int line_of(int offset) const;
	int line_indent(int line) const;
	int line_end(int line) const;
	int first_leaf_from(int offset) const;
	std::string leaf_text(int i) const;
	int opener_of(int line) const; /* the line `line` closes or continues, -1 = none */
	TokenType role(int i, int line) const;

	TSParser *mParser = nullptr;
	TSTree *mTree = nullptr;
	std::vector<Kind> mSymbolKind; /* tree-sitter symbol -> Kind */

	std::string mText;
	int mRevision = -1;
	int mParses = 0;
	bool mCsd = false;
	std::vector<int> mLineStarts;
	std::vector<Leaf> mLeaves; /* document order */
	std::vector<LineInfo> mLines;
	std::vector<std::vector<Token>> mLineTokens;
	std::vector<bool> mLineValid;
};

/* Spaces + tabs at the start of `line`. */
int leading_ws(const std::string &line);

} // namespace csc
