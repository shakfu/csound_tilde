/*
    csound~ : A MaxMSP external interface for the Csound API.

    This software is free software; you can redistribute it and/or
    modify it under the terms of the GNU Lesser General Public
    License as published by the Free Software Foundation; either
    version 2.1 of the License, or (at your option) any later version.
*/

#include "seqfile.h"

#include <cstring>
#include <locale>
#include <sstream>

namespace dvx {
namespace seqfile {

namespace {

const int MAGIC = 0x1357;

/* ---- text helpers ---- */

std::string to_text(double v)
{
	std::ostringstream o;
	o.imbue(std::locale::classic());
	o.precision(17);
	o << v;
	return o.str();
}

bool parse_int(const std::string & s, int & out)
{
	std::istringstream i(s);
	i.imbue(std::locale::classic());
	i >> out;
	return !i.fail();
}

bool parse_double(const std::string & s, double & out)
{
	std::istringstream i(s);
	i.imbue(std::locale::classic());
	i >> out;
	return !i.fail();
}

/* A parsed XML element or JSON value: `text` for leaves, `kids` in file order. */
struct Node
{
	std::string tag;
	std::string text;
	std::vector<Node> kids;

	const Node * child(const char * t) const
	{
		for(const Node & k : kids)
			if(k.tag == t) return &k;
		return nullptr;
	}
};

/* Events from the node holding the Event children. */
bool events_from(const Node & events, std::vector<Event> & out, std::string & err)
{
	for(const Node & n : events.kids)
	{
		Event e;
		const Node *type = n.child("type"), *time = n.child("time");
		if(!type || !time || !parse_int(type->text, e.type) || !parse_int(time->text, e.time))
		{
			err = "event without a numeric type and time";
			return false;
		}
		const Node *name = n.child("name");
		switch(e.type)
		{
		case EVENT_TYPE_CSOUND:
		{
			const Node *ev = n.child("e");
			if(!ev) { err = "csound event without e"; return false; }
			e.text = ev->text;
			break;
		}
		case EVENT_TYPE_CONTROL:
		{
			const Node *v = n.child("value");
			if(!name || !v || !parse_double(v->text, e.value)) { err = "control event without name and value"; return false; }
			e.name = name->text;
			break;
		}
		case EVENT_TYPE_STRING:
		{
			const Node *s = n.child("string");
			if(!name || !s) { err = "string event without name and string"; return false; }
			e.name = name->text;
			e.text = s->text;
			break;
		}
		case EVENT_TYPE_MIDI:
		{
			const Node *size = n.child("size"), *bytes = n.child("bytes");
			int count = 0;
			if(!size || !bytes || !parse_int(size->text, count) || count < 1 || count > MAX_MIDI_MESSAGE_SIZE)
			{
				err = "midi event without a size of 1-3 and bytes";
				return false;
			}
			std::istringstream in(bytes->text);
			for(int i = 0, b; i < count; i++)
			{
				if(!(in >> b) || b < 0 || b > 255) { err = "midi event with a bad byte"; return false; }
				e.bytes.push_back((uint8_t)b);
			}
			break;
		}
		default:
			err = "unknown event type " + type->text;
			return false;
		}
		out.push_back(e);
	}
	return true;
}

/* Leaf fields of one event, in the order PropertyTree wrote them. */
std::vector<std::pair<const char *, std::string>> fields(const Event & e)
{
	std::vector<std::pair<const char *, std::string>> f;
	f.emplace_back("type", std::to_string(e.type));
	f.emplace_back("time", std::to_string(e.time));
	switch(e.type)
	{
	case EVENT_TYPE_CSOUND:
		f.emplace_back("e", e.text);
		break;
	case EVENT_TYPE_CONTROL:
		f.emplace_back("name", e.name);
		f.emplace_back("value", to_text(e.value));
		break;
	case EVENT_TYPE_STRING:
		f.emplace_back("name", e.name);
		f.emplace_back("string", e.text);
		break;
	case EVENT_TYPE_MIDI:
	{
		std::string b;
		for(uint8_t v : e.bytes) b += (b.empty() ? "" : " ") + std::to_string(v);
		f.emplace_back("size", std::to_string(e.bytes.size()));
		f.emplace_back("bytes", b);
		break;
	}
	}
	return f;
}

/* ---- binary ---- */

void put_int(std::string & out, int v) { out.append((const char *)&v, sizeof v); }

void put_block(std::string & out, const void * p, int len)
{
	put_int(out, len);
	out.append((const char *)p, (size_t)len);
}

std::string write_binary(const std::vector<Event> & events)
{
	std::string out;
	put_int(out, MAGIC);
	put_int(out, (int)events.size());
	for(const Event & e : events)
	{
		put_int(out, e.type);
		put_int(out, e.time);
		switch(e.type)
		{
		case EVENT_TYPE_CSOUND:
			put_block(out, e.text.c_str(), (int)e.text.size() + 1);
			put_block(out, "", 0);
			break;
		case EVENT_TYPE_CONTROL:
		{
			float v = (float)e.value;
			put_block(out, e.name.c_str(), (int)e.name.size() + 1);
			put_block(out, &v, sizeof v);
			break;
		}
		case EVENT_TYPE_STRING:
			put_block(out, e.name.c_str(), (int)e.name.size() + 1);
			put_block(out, e.text.c_str(), (int)e.text.size() + 1);
			break;
		case EVENT_TYPE_MIDI:
			put_block(out, e.bytes.data(), (int)e.bytes.size());
			put_block(out, "", 0);
			break;
		}
	}
	return out;
}

class Reader
{
public:
	Reader(const std::string & d) : m_d(d) {}

	bool get_int(int & v)
	{
		if(m_d.size() - m_pos < sizeof v) return false;
		memcpy(&v, m_d.data() + m_pos, sizeof v);
		m_pos += sizeof v;
		if(m_swap) v = (int)__builtin_bswap32((uint32_t)v);
		return true;
	}

	bool get_block(std::string & v)
	{
		int len;
		if(!get_int(len) || len < 0 || (size_t)len > m_d.size() - m_pos) return false;
		v.assign(m_d, m_pos, (size_t)len);
		m_pos += (size_t)len;
		return true;
	}

	bool m_swap = false;

private:
	const std::string & m_d;
	size_t m_pos = 0;
};

/* A block that holds a C string: the text before its first NUL. */
std::string c_str(const std::string & block) { return block.substr(0, block.find('\0')); }

bool read_binary(const std::string & data, std::vector<Event> & out, std::string & err)
{
	Reader r(data);
	int magic, count;
	if(!r.get_int(magic)) { err = "empty file"; return false; }
	if(magic != MAGIC)
	{
		if((int)__builtin_bswap32((uint32_t)magic) != MAGIC) { err = "not a csound~ sequence"; return false; }
		r.m_swap = true;
	}
	if(!r.get_int(count) || count < 0) { err = "truncated header"; return false; }
	for(int i = 0; i < count; i++)
	{
		Event e;
		std::string d1, d2;
		if(!r.get_int(e.type) || !r.get_int(e.time) || !r.get_block(d1) || !r.get_block(d2))
		{
			err = "truncated event " + std::to_string(i);
			return false;
		}
		switch(e.type)
		{
		case EVENT_TYPE_CSOUND:
			e.text = c_str(d1);
			break;
		case EVENT_TYPE_CONTROL:
		{
			uint32_t bits;
			float v;
			if(d2.size() != sizeof v) { err = "control event without a float"; return false; }
			memcpy(&bits, d2.data(), sizeof bits);
			if(r.m_swap) bits = __builtin_bswap32(bits);
			memcpy(&v, &bits, sizeof v);
			e.name = c_str(d1);
			e.value = v;
			break;
		}
		case EVENT_TYPE_STRING:
			e.name = c_str(d1);
			e.text = c_str(d2);
			break;
		case EVENT_TYPE_MIDI:
			if(d1.empty() || d1.size() > MAX_MIDI_MESSAGE_SIZE) { err = "midi event of bad size"; return false; }
			e.bytes.assign(d1.begin(), d1.end());
			break;
		default:
			err = "unknown event type " + std::to_string(e.type);
			return false;
		}
		out.push_back(e);
	}
	return true;
}

/* ---- XML ---- */

std::string xml_escape(const std::string & s)
{
	std::string o;
	for(char c : s)
	{
		switch(c)
		{
		case '<': o += "&lt;"; break;
		case '>': o += "&gt;"; break;
		case '&': o += "&amp;"; break;
		case '"': o += "&quot;"; break;
		case '\'': o += "&apos;"; break;
		default: o += c;
		}
	}
	return o;
}

std::string write_xml(const std::vector<Event> & events)
{
	std::string out = "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<Events>\n";
	for(const Event & e : events)
	{
		out += "    <Event>\n";
		for(const auto & f : fields(e))
			out += std::string("        <") + f.first + ">" + xml_escape(f.second) + "</" + f.first + ">\n";
		out += "    </Event>\n";
	}
	return out + "</Events>\n";
}

class XmlParser
{
public:
	XmlParser(const std::string & s) : m_s(s) {}

	bool parse(Node & root, std::string & err)
	{
		skip_misc();
		if(!element(root, 0)) { err = m_err.empty() ? "malformed XML" : m_err; return false; }
		return true;
	}

private:
	void skip_ws() { while(m_i < m_s.size() && isspace((unsigned char)m_s[m_i])) ++m_i; }

	bool starts(const char * p) const { return m_s.compare(m_i, strlen(p), p) == 0; }

	/* Prolog, comments and whitespace between elements. */
	void skip_misc()
	{
		for(;;)
		{
			skip_ws();
			const char * close = starts("<?") ? "?>" : starts("<!--") ? "-->" : nullptr;
			if(!close) return;
			size_t end = m_s.find(close, m_i);
			m_i = end == std::string::npos ? m_s.size() : end + strlen(close);
		}
	}

	bool text(std::string & out)
	{
		while(m_i < m_s.size() && m_s[m_i] != '<')
		{
			if(m_s[m_i] != '&') { out += m_s[m_i++]; continue; }
			size_t semi = m_s.find(';', m_i);
			if(semi == std::string::npos) return false;
			const std::string ent = m_s.substr(m_i + 1, semi - m_i - 1);
			if(ent == "lt") out += '<';
			else if(ent == "gt") out += '>';
			else if(ent == "amp") out += '&';
			else if(ent == "quot") out += '"';
			else if(ent == "apos") out += '\'';
			else if(ent.size() > 1 && ent[0] == '#')
			{
				long c = ent[1] == 'x' ? strtol(ent.c_str() + 2, nullptr, 16) : strtol(ent.c_str() + 1, nullptr, 10);
				if(c <= 0 || c > 127) return false; // the writer only escapes ASCII
				out += (char)c;
			}
			else return false;
			m_i = semi + 1;
		}
		return true;
	}

	bool element(Node & n, int depth)
	{
		if(depth > 8 || !starts("<")) return false;
		size_t end = m_s.find('>', m_i);
		if(end == std::string::npos) return false;
		std::string head = m_s.substr(m_i + 1, end - m_i - 1);
		m_i = end + 1;
		bool empty = !head.empty() && head.back() == '/';
		if(empty) head.pop_back();
		n.tag = head.substr(0, head.find_first_of(" \t\r\n"));
		if(n.tag.empty()) return false;
		if(empty) return true;
		for(;;)
		{
			std::string t;
			if(!text(t)) return false;
			n.text += t;
			skip_misc();
			if(m_i >= m_s.size()) return false;
			if(starts("</"))
			{
				size_t close = m_s.find('>', m_i);
				if(close == std::string::npos || m_s.substr(m_i + 2, close - m_i - 2) != n.tag)
				{
					m_err = "mismatched </" + n.tag + ">";
					return false;
				}
				m_i = close + 1;
				if(!n.kids.empty()) n.text.clear(); // whitespace between children
				return true;
			}
			n.kids.emplace_back();
			if(!element(n.kids.back(), depth + 1)) return false;
		}
	}

	const std::string & m_s;
	size_t m_i = 0;
	std::string m_err;
};

/* ---- JSON ---- */

std::string json_escape(const std::string & s)
{
	std::string o = "\"";
	for(char c : s)
	{
		switch(c)
		{
		case '"': o += "\\\""; break;
		case '\\': o += "\\\\"; break;
		case '\n': o += "\\n"; break;
		case '\r': o += "\\r"; break;
		case '\t': o += "\\t"; break;
		default:
			if((unsigned char)c < 0x20)
			{
				char buf[8];
				snprintf(buf, sizeof buf, "\\u%04x", c);
				o += buf;
			}
			else o += c;
		}
	}
	return o + "\"";
}

std::string write_json(const std::vector<Event> & events)
{
	if(events.empty()) return "{\n    \"Events\": \"\"\n}\n";
	std::string out = "{\n    \"Events\": {\n";
	for(size_t i = 0; i < events.size(); i++)
	{
		out += "        \"Event\": {\n";
		const auto f = fields(events[i]);
		for(size_t j = 0; j < f.size(); j++)
			out += std::string("            \"") + f[j].first + "\": " + json_escape(f[j].second) + (j + 1 < f.size() ? ",\n" : "\n");
		out += i + 1 < events.size() ? "        },\n" : "        }\n";
	}
	return out + "    }\n}\n";
}

/* Objects keep duplicate keys in order: PropertyTree wrote every event as "Event". */
class JsonParser
{
public:
	JsonParser(const std::string & s) : m_s(s) {}

	bool parse(Node & root, std::string & err)
	{
		if(!value(root, 0)) { err = "malformed JSON"; return false; }
		ws();
		if(m_i != m_s.size()) { err = "trailing data after JSON"; return false; }
		return true;
	}

private:
	void ws() { while(m_i < m_s.size() && isspace((unsigned char)m_s[m_i])) ++m_i; }

	bool eat(char c)
	{
		ws();
		if(m_i < m_s.size() && m_s[m_i] == c) { ++m_i; return true; }
		return false;
	}

	bool string(std::string & out)
	{
		if(!eat('"')) return false;
		while(m_i < m_s.size())
		{
			char c = m_s[m_i++];
			if(c == '"') return true;
			if(c != '\\') { out += c; continue; }
			if(m_i >= m_s.size()) return false;
			c = m_s[m_i++];
			switch(c)
			{
			case 'n': out += '\n'; break;
			case 'r': out += '\r'; break;
			case 't': out += '\t'; break;
			case 'b': out += '\b'; break;
			case 'f': out += '\f'; break;
			case 'u':
			{
				if(m_s.size() - m_i < 4) return false;
				long cp = strtol(m_s.substr(m_i, 4).c_str(), nullptr, 16);
				m_i += 4;
				if(cp < 0x80) out += (char)cp;
				else if(cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3F)); }
				else { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
				break;
			}
			default: out += c; // \" \\ \/
			}
		}
		return false;
	}

	bool value(Node & n, int depth)
	{
		if(depth > 8) return false;
		ws();
		if(m_i >= m_s.size()) return false;
		char c = m_s[m_i];
		if(c == '"') return string(n.text);
		if(c == '{' || c == '[')
		{
			const bool obj = c == '{';
			++m_i;
			if(eat(obj ? '}' : ']')) return true;
			do
			{
				n.kids.emplace_back();
				Node & k = n.kids.back();
				if(obj && (!string(k.tag) || !eat(':'))) return false;
				if(!value(k, depth + 1)) return false;
			} while(eat(','));
			return eat(obj ? '}' : ']');
		}
		// number, true, false, null: keep the literal text
		size_t start = m_i;
		while(m_i < m_s.size() && !strchr(",}] \t\r\n", m_s[m_i])) ++m_i;
		n.text = m_s.substr(start, m_i - start);
		return m_i > start;
	}

	const std::string & m_s;
	size_t m_i = 0;
};

} // namespace

Format format_for(const std::string & path)
{
	std::string p = path;
	for(char & c : p) c = (char)tolower((unsigned char)c);
	auto ends = [&](const char * ext) {
		const size_t n = strlen(ext);
		return p.size() >= n && p.compare(p.size() - n, n, ext) == 0;
	};
	if(ends(".json")) return Json;
	if(ends(".xml")) return Xml;
	return Binary;
}

std::string write(const std::vector<Event> & events, Format f)
{
	switch(f)
	{
	case Json: return write_json(events);
	case Xml: return write_xml(events);
	default: return write_binary(events);
	}
}

bool read(const std::string & data, Format f, std::vector<Event> & out, std::string & err)
{
	if(f == Binary) return read_binary(data, out, err);
	Node root;
	if(f == Xml)
	{
		if(!XmlParser(data).parse(root, err)) return false;
		if(root.tag != "Events") { err = "root element is not Events"; return false; }
		return events_from(root, out, err);
	}
	if(!JsonParser(data).parse(root, err)) return false;
	const Node * events = root.child("Events");
	if(!events) { err = "no Events"; return false; }
	return events_from(*events, out, err);
}

} // namespace seqfile
} // namespace dvx
