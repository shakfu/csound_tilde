// SPDX-License-Identifier: LGPL-2.1-or-later
/* midiout_test.cpp -- the MIDI output queue: order, wraparound, all-or-nothing push. */

#include "test.h"

#include "midiout.h"

#include <thread>
#include <vector>

using dvx::MidiOutQueue;

TEST(midiout_fifo)
{
	MidiOutQueue q;
	const uint8_t on[3] = {0x90, 64, 90}, off[3] = {0x80, 64, 0};
	CHECK(q.Push(on, 3));
	CHECK(q.Push(off, 3));
	uint8_t b[8];
	CHECK_EQ(q.Pop(b, 8), (size_t)6);
	CHECK(b[0] == 0x90 && b[2] == 90 && b[3] == 0x80 && b[5] == 0);
	CHECK_EQ(q.Pop(b, 8), (size_t)0);
}

TEST(midiout_full_drops_whole_message)
{
	MidiOutQueue q;
	std::vector<uint8_t> fill(MidiOutQueue::CAPACITY - 2, 1);
	CHECK(q.Push(fill.data(), fill.size()));
	const uint8_t msg[3] = {0x90, 60, 100};
	CHECK(!q.Push(msg, 3)); // 2 bytes free: nothing is added
	std::vector<uint8_t> out(MidiOutQueue::CAPACITY);
	CHECK_EQ(q.Pop(out.data(), out.size()), fill.size());
}

TEST(midiout_wraparound)
{
	MidiOutQueue q;
	std::vector<uint8_t> big(MidiOutQueue::CAPACITY - 1, 7), out(MidiOutQueue::CAPACITY);
	CHECK(q.Push(big.data(), big.size()));
	CHECK_EQ(q.Pop(out.data(), big.size()), big.size());
	const uint8_t msg[3] = {0xB0, 7, 127}; // straddles the end of the ring
	CHECK(q.Push(msg, 3));
	CHECK_EQ(q.Pop(out.data(), 3), (size_t)3);
	CHECK(out[0] == 0xB0 && out[1] == 7 && out[2] == 127);
}

TEST(midiout_threads)
{
	// One writer pushes 3-byte messages while the reader pops: every byte arrives once, in order.
	MidiOutQueue q;
	const int N = 20000;
	std::thread writer([&] {
		for(int i = 0; i < N; i++)
		{
			const uint8_t m[3] = {0x90, (uint8_t)(i & 0x7f), (uint8_t)((i >> 7) & 0x7f)};
			while(!q.Push(m, 3)) std::this_thread::yield();
		}
	});
	std::vector<uint8_t> got;
	uint8_t b[256];
	while(got.size() < (size_t)N * 3)
	{
		const size_t n = q.Pop(b, sizeof b);
		got.insert(got.end(), b, b + n);
	}
	writer.join();
	bool ok = true;
	for(int i = 0; i < N && ok; i++)
		ok = got[3 * i] == 0x90 && got[3 * i + 1] == (i & 0x7f) && got[3 * i + 2] == ((i >> 7) & 0x7f);
	CHECK(ok);
}
