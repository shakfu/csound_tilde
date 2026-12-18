// SPDX-License-Identifier: MIT
/* words.cpp -- see words.h. */

#include "core/words.h"

#include <algorithm>

namespace csc {

const std::vector<std::string> &csound_keywords() {
	static const std::vector<std::string> v = {
		"cigoto", "do", "else", "elseif", "endif", "endin", "endop", "endstruct", "enduntil", "endwhile",
		"fi", "goto", "if", "igoto", "init", "instr", "ithen", "kgoto", "kthen", "ksmps", "nchnls",
		"nchnls_i", "od", "opcode", "sr", "struct", "then", "tigoto", "until", "while", "xin", "xout",
		"0dbfs", "A4"};
	return v;
}

/* Sorted (ASCII), from the vendored Csound 7 by source/scripts/gen_csound_opcodes.py. */
const std::vector<std::string> &csound_opcodes() {
	static const std::vector<std::string> v = {
#include "core/csound_opcodes.inc"
	};
	return v;
}

bool is_opcode(const std::string &name) {
	const std::vector<std::string> &v = csound_opcodes();
	return std::binary_search(v.begin(), v.end(), name);
}

static bool is_head(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
static bool is_tail(char c) { return is_head(c) || (c >= '0' && c <= '9'); }

void Words::sync(const std::string &text, int revision) {
	if (mSynced && revision == mRevision)
		return;
	mSynced = true;
	mRevision = revision;
	++mScans;
	mNames.clear();
	for (const std::string &b : csound_opcodes())
		mNames[b].kind = KindFunction;
	for (const std::string &k : csound_keywords())
		mNames[k].kind = KindKeyword;
	const size_t n = text.size();
	for (size_t i = 0; i < n;) {
		/* An identifier cannot start right after a digit or another identifier byte. */
		if (is_head(text[i]) && (i == 0 || !is_tail(text[i - 1]))) {
			size_t j = i + 1;
			while (j < n && is_tail(text[j]))
				++j;
			++mNames[text.substr(i, j - i)].freq;
			i = j;
		} else {
			++i;
		}
	}
}

int Words::count(const std::string &name) const {
	auto it = mNames.find(name);
	return it == mNames.end() ? 0 : it->second.freq;
}

std::vector<CompletionItem> Words::query(const std::string &prefix, int limit) const {
	std::vector<std::pair<const std::string *, const Entry *>> hits;
	for (const auto &kv : mNames)
		if (kv.first != prefix && kv.first.compare(0, prefix.size(), prefix) == 0)
			hits.emplace_back(&kv.first, &kv.second);
	std::sort(hits.begin(), hits.end(), [](const auto &a, const auto &b) {
		if (a.second->freq != b.second->freq)
			return a.second->freq > b.second->freq;
		if (a.first->size() != b.first->size())
			return a.first->size() < b.first->size();
		return *a.first < *b.first;
	});
	if (limit > 0 && (int)hits.size() > limit)
		hits.resize((size_t)limit);
	std::vector<CompletionItem> out;
	for (const auto &h : hits) {
		CompletionItem it;
		it.label = it.insert = *h.first;
		it.kind = h.second->kind;
		out.push_back(it);
	}
	return out;
}

} // namespace csc
