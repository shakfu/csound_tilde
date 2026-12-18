// SPDX-License-Identifier: MIT
/* words.h -- local completion source: document identifiers, Csound keywords and opcodes. */

#pragma once

#include "core/completion_item.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace csc {

const std::vector<std::string> &csound_keywords();
const std::vector<std::string> &csound_opcodes(); /* sorted */
bool is_opcode(const std::string &name);

class Words {
  public:
	enum Kind { KindText = 1, KindFunction = 3, KindKeyword = 14 }; /* LSP CompletionItemKind */

	/* Rescans `text` only when `revision` differs from the last sync. */
	void sync(const std::string &text, int revision);

	/* Names starting with `prefix` (case-sensitive), `prefix` itself excluded,
	 * by frequency desc, length asc, name. `limit <= 0`: no limit. */
	std::vector<CompletionItem> query(const std::string &prefix, int limit) const;

	int count(const std::string &name) const; /* occurrences in the document */
	int scans() const { return mScans; }

  private:
	struct Entry {
		int freq = 0;
		int kind = KindText;
	};
	std::unordered_map<std::string, Entry> mNames;
	int mRevision = -1;
	bool mSynced = false;
	int mScans = 0;
};

} // namespace csc
