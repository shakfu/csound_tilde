// SPDX-License-Identifier: LGPL-2.1-or-later
/* argscan.h -- read a Csound command line by option structure, not by substring.
 * A flag is a short option's first letter ("-dm0" is -d) or a long option's name
 * ("--output=x"). File names such as "synth-osc.csd" are never flags. */

#pragma once

#include <list>
#include <string>

namespace dvx {
namespace argscan {

enum class FileKind { None, Csd, Orc, Sco };

/* What csound~ needs to know about the options in a command line. */
struct Flags {
	bool d = false;      // -d, --nodisplays
	bool g = false;      // -g, --asciidisplay
	bool M = false;      // -M, --midi-device=
	bool rtmidi = false; // -+rtmidi=
	bool F = false;      // -F, --midifile=
	bool T = false;      // -T, --terminate-on-midi
	bool render = false; // the last -o / --output= names a file, not dac or devaudio
};

/* The flags in `args`, which excludes argv[0]. */
Flags scan(const std::list<std::string> & args);

/* The input file `arg` names, by suffix in any case. `prev` is the argument before
   it: the value of a separate -o or -i is a sound file, never a csd/orc/sco. */
FileKind file_kind(const std::string & arg, const std::string & prev);

/* `args` without -r/-k/--sample-rate=/--control-rate= and their separate values. */
std::list<std::string> without_sr_kr(const std::list<std::string> & args);

} // namespace argscan
} // namespace dvx
