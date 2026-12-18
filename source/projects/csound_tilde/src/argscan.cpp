// SPDX-License-Identifier: LGPL-2.1-or-later
#include "argscan.h"

#include <cctype>
#include <iterator>

namespace dvx {
namespace argscan {

namespace {

bool starts_with(const std::string & s, const char *p)
{
	return s.compare(0, std::char_traits<char>::length(p), p) == 0;
}

/* "-x...": a short option, not "-", "--..." or "-+...". */
bool is_short(const std::string & a)
{
	return a.size() >= 2 && a[0] == '-' && a[1] != '-' && a[1] != '+';
}

/* "--name" or "--name=value" -> "name". */
std::string long_name(const std::string & a)
{
	const size_t eq = a.find('=');
	return a.substr(2, eq == std::string::npos ? std::string::npos : eq - 2);
}

/* Csound sends audio to the device for dac... and devaudio...; anything else is a file. */
bool is_device(const std::string & out)
{
	return starts_with(out, "dac") || starts_with(out, "devaudio");
}

bool ends_with_ci(const std::string & s, const char *suffix)
{
	const size_t n = std::char_traits<char>::length(suffix);
	if(s.size() < n) return false;
	for(size_t i = 0; i < n; i++)
		if(std::tolower((unsigned char)s[s.size() - n + i]) != suffix[i]) return false;
	return true;
}

} // namespace

Flags scan(const std::list<std::string> & args)
{
	Flags f;
	for(auto it = args.begin(); it != args.end(); ++it)
	{
		const std::string & a = *it;
		if(starts_with(a, "-+rtmidi")) f.rtmidi = true;
		else if(starts_with(a, "--") && a.size() > 2)
		{
			const std::string n = long_name(a);
			if(n == "nodisplays") f.d = true;
			else if(n == "asciidisplay") f.g = true;
			else if(n == "midi-device") f.M = true;
			else if(n == "midifile") f.F = true;
			else if(n == "terminate-on-midi") f.T = true;
			else if(n == "output" && a.size() > 9) f.render = !is_device(a.substr(9));
		}
		else if(is_short(a))
		{
			switch(a[1])
			{
			case 'd': f.d = true; break;
			case 'g': f.g = true; break;
			case 'M': f.M = true; break;
			case 'F': f.F = true; break;
			case 'T': f.T = true; break;
			case 'o':
				if(a.size() > 2) f.render = !is_device(a.substr(2));
				else if(std::next(it) != args.end()) f.render = !is_device(*++it);
				break;
			}
		}
	}
	return f;
}

FileKind file_kind(const std::string & arg, const std::string & prev)
{
	if(arg.empty() || arg[0] == '-' || prev == "-o" || prev == "-i") return FileKind::None;
	if(ends_with_ci(arg, ".csd")) return FileKind::Csd;
	if(ends_with_ci(arg, ".orc")) return FileKind::Orc;
	if(ends_with_ci(arg, ".sco")) return FileKind::Sco;
	return FileKind::None;
}

std::list<std::string> without_sr_kr(const std::list<std::string> & args)
{
	std::list<std::string> out;
	for(auto it = args.begin(); it != args.end(); ++it)
	{
		const std::string & a = *it;
		if(starts_with(a, "--sample-rate=") || starts_with(a, "--control-rate=")) continue;
		if(is_short(a) && (a[1] == 'r' || a[1] == 'k'))
		{
			if(a.size() == 2 && std::next(it) != args.end()) ++it; // separate value
			continue;
		}
		out.push_back(a);
	}
	return out;
}

} // namespace argscan
} // namespace dvx
