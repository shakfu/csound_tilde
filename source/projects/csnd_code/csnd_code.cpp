// SPDX-License-Identifier: MIT
/* csnd_code.cpp -- the editor for [csound~] on mxcode. A span goes out as
 * `orc <code>`, `score <code>` or `csd <code>`, by where it sits. */

#include "mxcode/max/mxcode.h"

#include "csnd_syntax.h"

using namespace mxc;
using namespace csndc;

namespace {

class Csnd : public Language {
  public:
	explicit Csnd(t_mxcode *x) : Language(x) {
		std::vector<CompletionItem> vocab;
		auto add = [&](const std::string &name, int kind) {
			CompletionItem it;
			it.label = it.insert = name;
			it.kind = kind;
			vocab.push_back(it);
		};
		for (const std::string &k : csound_keywords())
			add(k, Words::KindKeyword);
		for (const std::string &o : csound_opcodes())
			add(o, Words::KindFunction);
		set_vocabulary(x, std::move(vocab));
	}

	Syntax &syntax() override { return mSyn; }

	void emit(const std::string &code, const EvalSpan &span, EvalMode, int) override {
		std::string c = code;
		if (c.back() != '\n')
			c += '\n'; /* the orchestra parser needs a newline after endin */
		t_atom a;
		atom_setsym(&a, gensym(c.c_str()));
		outlet_anything((t_outlet *)x->outlet, gensym(eval_kind_name(span.kind)), 1, &a);
	}

	std::string title_right() override {
		State &st = *x->st;
		mSyn.update(st.ed.text(), st.ed.revision());
		return mSyn.is_csd() ? "csound | csd" : "csound | orc";
	}

  private:
	CsndSyntax mSyn;
};

} // namespace

/* eval: the document (or selection); evalblock: the block under the caret. */
static void csnd_code_eval(t_mxcode *x) { evaluate(x, EvalModeDocument); }
static void csnd_code_evalblock(t_mxcode *x) { evaluate(x, EvalModeBlock); }

static void init(t_class *c) {
	class_addmethod(c, (method)csnd_code_eval, "eval", 0);
	class_addmethod(c, (method)csnd_code_evalblock, "evalblock", 0);
}

void ext_main(void *r) {
	Spec s;
	s.name = "csnd_code";
	s.create = [](t_mxcode *x) -> Language * { return new Csnd(x); };
	s.init = init;
	s.label = "csound";
	s.ext = "csd";
	s.outlet_assist = "orc / score / csd messages for csound~";
	s.height = 200;
	s.color_attrs[RoleType] = "variablecolor";
	s.color_attrs[RoleMeta] = "directivecolor";
	s.color_attrs[RoleSpecial] = "pfieldcolor";
	s.color_labels[RoleType] = "Variable Color";
	s.color_labels[RoleMeta] = "Directive Color";
	s.color_labels[RoleSpecial] = "P-Field Color";
	register_class(s);
}
