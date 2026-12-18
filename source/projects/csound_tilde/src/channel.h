/*
    csound~ : A MaxMSP external interface for the Csound API.
    
    Created by Davis Pyon on 2/4/06.
    Copyright 2006-2010 Davis Pyon. All rights reserved.
    
    LICENSE AGREEMENT
    
    This software is free software; you can redistribute it and/or
    modify it under the terms of the GNU Lesser General Public
    License as published by the Free Software Foundation; either
    version 2.1 of the License, or (at your option) any later version.
    
    This software is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
    Lesser General Public License for more details.
    
    You should have received a copy of the GNU Lesser General Public
    License along with this software; if not, write to the Free Software
    Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/

#ifndef _CHANNEL_H
#define _CHANNEL_H

#include "includes.h"
#include "definitions.h"
#include "csound.h"
#include "Lock.h"
#include "atom_buffer.h"
#include <map>
#include <vector>

typedef enum { IN_ = 0, OUT_ = 1 } Direction;

namespace dvx {

/* One named Csound bus channel (control or string) and its last known value.
   m_ptr points into Csound (cs_float* or STRINGDAT*) while compiled, else null. */
class ChannelObject
{
public:
	ChannelObject(CSOUND *csound, const std::string & name, int type);

	bool IsControlChannel() const { return (m_type & CSOUND_CHANNEL_TYPE_MASK) == CSOUND_CONTROL_CHANNEL; }
	bool IsStringChannel() const { return (m_type & CSOUND_CHANNEL_TYPE_MASK) == CSOUND_STRING_CHANNEL; }

	void SetVal(cs_float val);              // m_value and, if bound, the Csound channel
	void SetStringVal(const std::string & s); // m_str_value and, if bound, the Csound channel
	const char * CsoundString() const;     // bound string channel's text, else null

	// IN_: copy our value into Csound. OUT_: copy Csound's value into ours.
	void SyncVal(Direction d);

	CSOUND *m_csound;
	std::string m_name;
	int m_type;              // CSOUND_*_CHANNEL | CSOUND_INPUT/OUTPUT_CHANNEL
	cs_float m_value;
	std::string m_str_value;
	bool m_dirty;            // value changed since last output
	void *m_ptr;
	t_symbol *m_sym;         // gensym(m_name), cached
};

/* The channels csound~ reads (IN_) or writes (OUT_). Public members lock m_lock. */
class ChannelGroup
{
public:
	ChannelGroup(t_object *o, CSOUND *c, Direction d);

	/* Unbind every channel from Csound (before reset). */
	void ClearPtrs();

	/* dest = value of control channel `name`; 0 and false if there is none. */
	bool GetVal(const char *name, cs_float *dest);

	/* Same for a string channel; false if there is none. */
	bool GetString(const char *name, std::string & dest);

	/* Bind every channel Csound lists and every channel we hold.
	   Call only while compiled and performing. */
	void GetPtrs();

	/* Find or create channel `name` and set its value (bound or not). */
	bool SetVal(const char *name, int type, cs_float val);
	bool SetVal(const char *name, int type, const char *str);

	/* As SetVal, binding the channel to Csound first. Call only while compiled. */
	bool SetValAndSync(const char *name, int type, cs_float val);
	bool SetValAndSync(const char *name, int type, const char *str);

	enum { AUDIO_THREAD, CLOCK_THREAD };

	/* Buffer (name, value) pairs for changed channels in this thread's atom_buffer,
	   then send them with SendDirtyChannels(). */
	void ProcessDirtyChannels(int thread);
	void SendDirtyChannels(void *outlet, int thread);

	/* Current values, for the sequencer's initial events. */
	std::vector<ChannelObject> Snapshot();

private:
	ChannelGroup(const ChannelGroup &) = delete;
	ChannelGroup & operator=(const ChannelGroup &) = delete;

	ChannelObject* FindCreateChannel(const char *name, int type); // not locked
	ChannelObject* FindChannel(const char *name);                 // not locked
	void Bind(ChannelObject & co);                                // not locked

	std::map<std::string, ChannelObject> m_channels;
	Direction m_direction;
	t_object *m_obj;
	CSOUND *m_csound;
	DEFAULT_LOCK_TYPE m_lock;
	atom_buffer m_audio_thread_atom_buffer;
	atom_buffer m_clock_thread_atom_buffer;
};

} // namespace dvx

#endif
