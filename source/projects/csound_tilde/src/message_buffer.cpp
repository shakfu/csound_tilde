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

#include "message_buffer.h"

using namespace dvx;

void message_buffer::add(int type, const std::string & s)
{
	ScopedLock k(m_lock);
	// Silently drop past _LIMIT: this runs inside Csound callbacks, where posting can hang.
	if(m_q.size() < _LIMIT)
		m_q.emplace_back(type, s);
}

void message_buffer::addv(int type, const char * fmt, ... )
{
	char text[MAX_STRING_LENGTH];
	va_list args;
	va_start(args, fmt);
	vsnprintf(text, sizeof(text), fmt, args);
	va_end(args);
	add(type, text);
}

void message_buffer::post()
{
	std::deque<message> q;
	{
		ScopedLock k(m_lock);
		q.swap(m_q);
	}
	for(const message & m : q)
	{
		switch(m.m_type)
		{
		case message::_NORMAL_MSG:  object_post(m_obj, "%s", m.m_string.c_str()); break;
		case message::_WARNING_MSG: object_warn(m_obj, "%s", m.m_string.c_str()); break;
		case message::_ERROR_MSG:   object_error(m_obj, "%s", m.m_string.c_str()); break;
		}
	}
}
