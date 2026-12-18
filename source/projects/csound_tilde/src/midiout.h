// SPDX-License-Identifier: LGPL-2.1-or-later
/* midiout.h -- MIDI bytes that Csound writes on its own thread (audio or render),
 * held until a Max clock sends them from the scheduler thread. Never allocates. */

#pragma once

#include <cstddef>
#include <cstdint>
#include <mutex>

namespace dvx {

class MidiOutQueue
{
public:
	enum { CAPACITY = 4096 };

	/* Adds all n bytes, or none if they do not fit. Returns false when dropped. */
	bool Push(const uint8_t *b, size_t n)
	{
		std::lock_guard<std::mutex> k(m_mutex);
		if(n > CAPACITY - m_size) return false;
		for(size_t i = 0; i < n; i++) m_data[(m_head + m_size + i) % CAPACITY] = b[i];
		m_size += n;
		return true;
	}

	/* Moves up to n bytes, oldest first, into b. Returns the count. */
	size_t Pop(uint8_t *b, size_t n)
	{
		std::lock_guard<std::mutex> k(m_mutex);
		if(n > m_size) n = m_size;
		for(size_t i = 0; i < n; i++) b[i] = m_data[(m_head + i) % CAPACITY];
		m_head = (m_head + n) % CAPACITY;
		m_size -= n;
		return n;
	}

private:
	std::mutex m_mutex;
	uint8_t m_data[CAPACITY];
	size_t m_head = 0, m_size = 0;
};

} // namespace dvx
