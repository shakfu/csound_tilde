/*
    csound~ : A MaxMSP external interface for the Csound API.

    This software is free software; you can redistribute it and/or
    modify it under the terms of the GNU Lesser General Public
    License as published by the Free Software Foundation; either
    version 2.1 of the License, or (at your option) any later version.
*/

/* seqfile.h -- recorded sequence events and their three file formats.
 *
 *   binary  magic 0x1357, then per event: type, time, data1, data2 (native ints)
 *   .xml    <Events><Event><type/><time/>...</Event>...</Events>
 *   .json   {"Events": {"Event": {...}, "Event": {...}}}, every value a string
 *
 * XML and JSON keep the layout Boost.PropertyTree wrote, so files from earlier
 * csound~ builds still load. No Max or Csound dependency. */

#ifndef _SEQFILE_H
#define _SEQFILE_H

#include "definitions.h"
#include <string>
#include <vector>

namespace dvx {

// File values; do not reorder.
enum { EVENT_TYPE_NONE = -1, EVENT_TYPE_CSOUND = 0, EVENT_TYPE_CONTROL, EVENT_TYPE_MIDI, EVENT_TYPE_STRING };

struct Event
{
	int type = EVENT_TYPE_NONE;
	int time = 0;              // ticks
	std::string name;          // control, string: channel name
	std::string text;          // csound: score line; string: channel value
	double value = 0;          // control
	std::vector<uint8_t> bytes; // midi: 1..MAX_MIDI_MESSAGE_SIZE bytes
};

namespace seqfile {

enum Format { Binary, Json, Xml };

/* By extension (case-insensitive): .json, .xml, else binary. */
Format format_for(const std::string & path);

std::string write(const std::vector<Event> & events, Format f);

/* False with `err` set on malformed input; `out` then holds the events read so far. */
bool read(const std::string & data, Format f, std::vector<Event> & out, std::string & err);

} // namespace seqfile
} // namespace dvx

#endif // _SEQFILE_H
