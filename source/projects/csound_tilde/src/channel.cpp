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

#include "channel.h"

using namespace dvx;

ChannelObject::ChannelObject(CSOUND *csound, const std::string & name, int type) :
	m_csound(csound), m_name(name), m_type(type), m_value(0), m_str_value(),
	m_dirty(true), m_ptr(nullptr), m_sym(gensym(name.c_str()))
{
}

void ChannelObject::SetVal(cs_float val)
{
	m_value = val;
	if(m_ptr && IsControlChannel())
		*(cs_float*)m_ptr = val;
	m_dirty = true;
}

void ChannelObject::SetStringVal(const std::string & s)
{
	m_str_value = s;
	if(m_ptr && IsStringChannel())
		csoundSetStringData(m_csound, (STRINGDAT*)m_ptr, s.c_str());
	m_dirty = true;
}

const char * ChannelObject::CsoundString() const
{
	if(!m_ptr || !IsStringChannel()) return nullptr;
	return csoundGetStringData(m_csound, (STRINGDAT*)m_ptr);
}

void ChannelObject::SyncVal(Direction d)
{
	if(!m_ptr) return;
	if(IN_ == d)
	{
		if(IsControlChannel()) *(cs_float*)m_ptr = m_value;
		else if(IsStringChannel()) csoundSetStringData(m_csound, (STRINGDAT*)m_ptr, m_str_value.c_str());
	}
	else
	{
		if(IsControlChannel()) m_value = *(cs_float*)m_ptr;
		else if(const char *s = CsoundString()) m_str_value = s;
		m_dirty = true;
	}
}

//----------------------------------------------------------------------------------------------------------

ChannelGroup::ChannelGroup(t_object *o, CSOUND *c, Direction d) :
	m_channels(), m_direction(d), m_obj(o), m_csound(c), m_lock("ChannelGroup"),
	m_audio_thread_atom_buffer(2),
	m_clock_thread_atom_buffer(2)
{
}

bool ChannelGroup::SetVal(const char *name, int type, cs_float val)
{
	ScopedLock lock(m_lock);
	ChannelObject *co = FindCreateChannel(name, type);
	if(!co || !co->IsControlChannel()) return false;
	co->SetVal(val);
	return true;
}

bool ChannelGroup::SetVal(const char *name, int type, const char *str)
{
	ScopedLock lock(m_lock);
	ChannelObject *co = FindCreateChannel(name, type);
	if(!co || !co->IsStringChannel()) return false;
	co->SetStringVal(str);
	return true;
}

bool ChannelGroup::SetValAndSync(const char *name, int type, cs_float val)
{
	ScopedLock lock(m_lock);
	ChannelObject *co = FindCreateChannel(name, type);
	if(!co || !co->IsControlChannel()) return false;
	if(!co->m_ptr) Bind(*co);
	co->SetVal(val);
	return true;
}

bool ChannelGroup::SetValAndSync(const char *name, int type, const char *str)
{
	ScopedLock lock(m_lock);
	ChannelObject *co = FindCreateChannel(name, type);
	if(!co || !co->IsStringChannel()) return false;
	if(!co->m_ptr) Bind(*co);
	co->SetStringVal(str);
	return true;
}

bool ChannelGroup::GetVal(const char *name, cs_float *dest)
{
	ScopedLock lock(m_lock);
	ChannelObject *co = FindChannel(name);
	if(co && co->IsControlChannel())
	{
		*dest = co->m_value;
		return true;
	}
	*dest = 0;
	return false;
}

bool ChannelGroup::GetString(const char *name, std::string & dest)
{
	ScopedLock lock(m_lock);
	ChannelObject *co = FindChannel(name);
	if(!co || !co->IsStringChannel()) return false;
	dest = co->m_str_value;
	return true;
}

void ChannelGroup::ProcessDirtyChannels(int thread)
{
	atom_buffer *b = thread == AUDIO_THREAD ? &m_audio_thread_atom_buffer : &m_clock_thread_atom_buffer;
	ScopedLock lock(m_lock);

	for(auto & entry : m_channels)
	{
		ChannelObject & co = entry.second;
		if(co.IsControlChannel())
		{
			if(co.m_ptr && *(cs_float*)co.m_ptr != co.m_value)
			{
				co.m_dirty = true;
				co.m_value = *(cs_float*)co.m_ptr;
			}
			if(co.m_dirty)
			{
				co.m_dirty = false;
				b->add(co.m_sym);
				b->add((double)co.m_value);
			}
		}
		else if(co.IsStringChannel())
		{
			const char *s = co.CsoundString();
			if(s && co.m_str_value != s)
			{
				co.m_dirty = true;
				co.m_str_value = s;
			}
			if(co.m_dirty)
			{
				co.m_dirty = false;
				b->add(co.m_sym);
				b->add(co.m_str_value.c_str());
			}
		}
	}
}

void ChannelGroup::SendDirtyChannels(void *outlet, int thread)
{
	atom_buffer *b = thread == AUDIO_THREAD ? &m_audio_thread_atom_buffer : &m_clock_thread_atom_buffer;
	b->send_tuples(outlet);
}

void ChannelGroup::Bind(ChannelObject & co)
{
	int result = csoundGetChannelPtr(m_csound, &co.m_ptr, co.m_name.c_str(), co.m_type);
	if(0 != result)
	{
		co.m_ptr = nullptr;
		object_error(m_obj, "Unable to get Csound channel \"%s\" (error %d).", co.m_name.c_str(), result);
	}
}

void ChannelGroup::GetPtrs()
{
	controlChannelInfo_t *list = nullptr;
	ScopedLock lock(m_lock);

	// Bind every control/string channel Csound lists, creating our side if needed.
	int n = csoundListChannels(m_csound, &list);
	if(CSOUND_MEMORY == n)
	{
		object_error(m_obj, "csoundListChannels() failed: Not enough memory.");
		return;
	}
	for(int i = 0; i < n; i++)
	{
		const int kind = list[i].type & CSOUND_CHANNEL_TYPE_MASK;
		if(kind != CSOUND_CONTROL_CHANNEL && kind != CSOUND_STRING_CHANNEL) continue;

		ChannelObject *co = FindChannel(list[i].name);
		const bool existed = co != nullptr;
		if(!co) co = FindCreateChannel(list[i].name, list[i].type);
		if(!co || (co->m_type & CSOUND_CHANNEL_TYPE_MASK) != kind) continue;
		Bind(*co);
		// Output channels sync in ProcessDirtyChannels(). An input channel we already
		// held keeps our value; a new one takes Csound's.
		if(IN_ == m_direction) co->SyncVal(existed ? IN_ : OUT_);
	}
	csoundDeleteChannelList(m_csound, list);

	// Create the channels we hold that Csound does not have yet.
	for(auto & entry : m_channels)
	{
		ChannelObject & co = entry.second;
		if(co.m_ptr) continue;
		Bind(co);
		co.SyncVal(m_direction);
	}
}

void ChannelGroup::ClearPtrs()
{
	ScopedLock lock(m_lock);
	for(auto & entry : m_channels) entry.second.m_ptr = nullptr;
}

std::vector<ChannelObject> ChannelGroup::Snapshot()
{
	ScopedLock lock(m_lock);
	std::vector<ChannelObject> v;
	for(auto & entry : m_channels) v.push_back(entry.second);
	return v;
}

ChannelObject* ChannelGroup::FindCreateChannel(const char *name, int type)
{
	return &m_channels.try_emplace(name, m_csound, name, type).first->second;
}

ChannelObject* ChannelGroup::FindChannel(const char *name)
{
	auto it = m_channels.find(name);
	return it == m_channels.end() ? nullptr : &it->second;
}
