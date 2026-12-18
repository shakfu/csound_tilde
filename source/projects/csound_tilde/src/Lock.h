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

#ifndef _LOCK_H
#define _LOCK_H

#include <mutex>

namespace dvx {

/* A non-recursive mutex. The name is kept for call sites that label locks. */
class Lock
{
public:
	explicit Lock(const char * = nullptr) {}
	Lock(const Lock &) = delete;
	Lock & operator=(const Lock &) = delete;

	void lock() { m_mutex.lock(); }
	void unlock() { m_mutex.unlock(); }

private:
	std::mutex m_mutex;
};

/* Locks `lock` for its lifetime when `doIt` is true. */
class ScopedLock
{
public:
	ScopedLock(Lock &lock, bool doIt = true) : m_lock(lock), m_doIt(doIt)
	{
		if(m_doIt) m_lock.lock();
	}
	~ScopedLock()
	{
		if(m_doIt) m_lock.unlock();
	}
	ScopedLock(const ScopedLock &) = delete;
	ScopedLock & operator=(const ScopedLock &) = delete;

private:
	Lock &m_lock;
	bool m_doIt;
};

} // namespace dvx

#define DEFAULT_LOCK_TYPE dvx::Lock

#endif // _LOCK_H
