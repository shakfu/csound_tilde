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

#include "sequencer.h"
#include <algorithm>
#include <fstream>
#include <sstream>

using namespace dvx;

Sequencer::Sequencer(t_object *o, CSOUND *c, ChannelGroup *g, MidiBuffer *m) :
	m_obj(o),
	m_events(),
	m_cur_event(0),
	m_csound(c),
	m_inChannelGroup(g),
	m_midiInputBuffer(m),
	m_lock("Sequencer"),
	m_time(0), m_timerRes(1), m_nticks(0), m_fticks(0), m_nSamples(0), m_sr(DEFAULT_SAMPLE_RATE),
	m_playing(false),
	m_recording(false),
	m_max_clock(NULL)
{
	m_max_clock = clock_new(this, (method)Sequencer_TimerCallback);
	SetBPM(DEFAULT_BPM);
	memset(m_ctrlMatrix, 128, MIDI_MATRIX_SIZE); // 128 = no value seen
	memset(m_activeNoteMatrix, 0, MIDI_MATRIX_SIZE);
}

Sequencer::~Sequencer()
{
	clock_unset(m_max_clock);
	freeobject((t_object *) m_max_clock);
	StopRecording();
	StopPlaying();
}

float Sequencer::CalcMsPerTick(float bpm)
{
	// 1 / ((beats/ms) * (ticks/beat))
	return (float)( 1.0 / (((double)bpm / 60000.0) * (double)TICK_RESOLUTION) );
}

void Sequencer::SetBPM(float bpm)
{
	if(bpm >= MIN_BPM && bpm <= MAX_BPM)
	{
		m_bpm = bpm;
		m_ms_per_tick = CalcMsPerTick(bpm);
		m_microSecPerBeat = (long) (60.0f * 1000000.0f / bpm);
	}
}

int Sequencer::AdvanceTicks()
{
	m_nticks = (int)((m_fticks + m_timerRes * 1000 * TICK_RESOLUTION) / m_microSecPerBeat);
	m_fticks += (int)((m_timerRes * 1000 * TICK_RESOLUTION) - (m_nticks * m_microSecPerBeat));
	return m_nticks;
}

namespace dvx
{
	void Sequencer_TimerCallback(Sequencer *s)
	{
		if(s->m_playing) s->ProcessEvents();
		s->m_time += s->AdvanceTicks();

		if(s->m_time >= MAX_TIME)
		{
			object_error(s->m_obj, "Maximum sequencer time reached. Stopping playing/recording.");
			if(s->m_playing) s->StopPlaying();
			if(s->m_recording) s->StopRecording();
		}

		if(s->m_recording || s->m_playing) clock_fdelay(s->m_max_clock, s->m_timerRes);
	}
} // namespace dvx

void Sequencer::SampleBasedTimerCallback()
{
	if(m_playing) ProcessEvents();
	m_time += AdvanceTicks();
	if(m_time >= MAX_TIME)
	{
		object_error(m_obj, "Stopping sequencer. Maximum time reached.");
		if(m_playing) StopPlaying();
		if(m_recording) StopRecording();
	}
}

void Sequencer::AdvanceSampleCount(int n)
{
	m_nSamples += n * 1000;
	while(m_nSamples >= m_sr)
	{
		m_nSamples -= m_sr;
		SampleBasedTimerCallback();
	}
}

void Sequencer::Insert(Event && e)
{
	auto at = std::upper_bound(m_events.begin(), m_events.end(), e.time,
		[](int t, const Event & x) { return t < x.time; });
	m_events.insert(at, std::move(e));
}

void Sequencer::StartRecording()
{
	if(m_playing) StopPlaying();
	if(m_recording) return;

	{
		ScopedLock k(m_lock);
		m_events.clear();
	}
	m_recording = true;
	m_time = m_nticks = m_fticks = 0;
	SetBPM(DEFAULT_BPM);

	// Time 0: the current value of every input channel and MIDI controller.
	for(const ChannelObject & co : m_inChannelGroup->Snapshot())
	{
		if(co.IsControlChannel())     AddControlEvent(co.m_name, co.m_value, true);
		else if(co.IsStringChannel()) AddStringEvent(co.m_name, co.m_str_value.c_str(), true);
	}
	for(csbyte ch = 0; ch < 16; ch++)
		for(csbyte ctrl = 0; ctrl < 128; ctrl++)
			if(m_ctrlMatrix[ch][ctrl] < 128)
			{
				csbyte buf[3] = { (csbyte)(0xB0 | ch), ctrl, m_ctrlMatrix[ch][ctrl] };
				AddMIDIEvent(buf, 3, true);
			}

	// Recorded events start at 1, after the initializing events at 0.
	m_time = 1;
	clock_fdelay(m_max_clock, m_timerRes);
}

void Sequencer::StopRecording()
{
	bool firstEventFound = false;
	int firstEventTime = 1;
	csbyte activeNoteMatrix[16][128];

	m_recording = false;
	memset(activeNoteMatrix, 0, MIDI_MATRIX_SIZE);

	/* Shift recorded events (time >= 1) so playback starts at once, and close
	   notes still held when recording stopped. */
	ScopedLock k(m_lock);

	for(Event & e : m_events)
	{
		if(e.time > 0)
		{
			if(!firstEventFound)
			{
				firstEventFound = true;
				firstEventTime = e.time;
			}
			e.time -= firstEventTime - 1; // same shift for all: order holds
		}

		if(e.type == EVENT_TYPE_MIDI && e.bytes.size() == 3)
		{
			const csbyte status = e.bytes[0] & 0xf0, chan = e.bytes[0] & 0x0f, pitch = e.bytes[1] & 0x7f;
			if(status == 0x90 && e.bytes[2] > 0)
				activeNoteMatrix[chan][pitch] += 1;
			else if((status == 0x80 || status == 0x90) && activeNoteMatrix[chan][pitch] > 0)
				activeNoteMatrix[chan][pitch] -= 1;
		}
	}

	for(int i=0; i<16; i++)
		for(int j=0; j<128; j++)
			if(activeNoteMatrix[i][j] > 0)
			{
				csbyte b[3] = { (csbyte)(0x80 | i), (csbyte)j, 0 };
				AddMIDIEvent(b, 3, false); // m_lock held above
			}
}

void Sequencer::StartPlaying()
{
	if(m_playing) StopPlaying();
	if(m_recording) StopRecording();
	ScopedLock k(m_lock);

	m_playing = true;
	m_cur_event = 0;
	m_time = m_nticks = m_fticks = 0;
	memset(m_activeNoteMatrix, 0, MIDI_MATRIX_SIZE);
	clock_fdelay(m_max_clock, m_timerRes);
}

void Sequencer::StopPlaying()
{
	ScopedLock k(m_lock);

	m_cur_event = 0;
	m_playing = false;
	m_time = m_nticks = m_fticks = 0;
	m_nSamples = 0;

	// Close notes still sounding.
	for(int i=0; i<16; i++)
		for(int j=0; j<128; j++)
			if(m_activeNoteMatrix[i][j] > 0)
			{
				csbyte b[3] = { (csbyte)(0x80 | i), (csbyte)j, 0 };
				m_midiInputBuffer->EnqueueBuffer(b, 3);
				m_activeNoteMatrix[i][j] = 0;
			}
}

bool Sequencer::AddCsoundEvent(const char *buf, bool lock)
{
	Event e;
	e.type = EVENT_TYPE_CSOUND;
	e.time = m_time;
	e.text = buf;
	ScopedLock k(m_lock, lock);
	Insert(std::move(e));
	return true;
}

bool Sequencer::AddControlEvent(const std::string &name, cs_float value, bool lock)
{
	Event e;
	e.type = EVENT_TYPE_CONTROL;
	e.time = m_time;
	e.name = name;
	e.value = value;
	ScopedLock k(m_lock, lock);
	Insert(std::move(e));
	return true;
}

bool Sequencer::AddStringEvent(const std::string &name, const char *str, bool lock)
{
	Event e;
	e.type = EVENT_TYPE_STRING;
	e.time = m_time;
	e.name = name;
	e.text = str;
	ScopedLock k(m_lock, lock);
	Insert(std::move(e));
	return true;
}

bool Sequencer::AddMIDIEvent(const csbyte *buf, int nBytes, bool lock)
{
	if(nBytes < 1 || nBytes > MAX_MIDI_MESSAGE_SIZE) return false;
	Event e;
	e.type = EVENT_TYPE_MIDI;
	e.time = m_time;
	e.bytes.assign(buf, buf + nBytes);
	ScopedLock k(m_lock, lock);
	Insert(std::move(e));
	return true;
}

void Sequencer::ProcessEvents()
{
	ScopedLock k(m_lock);

	if(m_cur_event >= m_events.size())
	{
		m_playing = false;
		return;
	}

	for(; m_cur_event < m_events.size() && m_events[m_cur_event].time <= m_time; ++m_cur_event)
	{
		const Event & e = m_events[m_cur_event];
		switch(e.type)
		{
		case EVENT_TYPE_CSOUND:
			csoundEventString(m_csound, e.text.c_str(), 0);
			break;
		case EVENT_TYPE_CONTROL:
			m_inChannelGroup->SetVal(e.name.c_str(), CSOUND_INPUT_CHANNEL | CSOUND_CONTROL_CHANNEL, (cs_float)e.value);
			break;
		case EVENT_TYPE_STRING:
			m_inChannelGroup->SetVal(e.name.c_str(), CSOUND_INPUT_CHANNEL | CSOUND_STRING_CHANNEL, e.text.c_str());
			break;
		case EVENT_TYPE_MIDI:
		{
			m_midiInputBuffer->EnqueueBuffer((csbyte*)e.bytes.data(), (int)e.bytes.size());
			if(e.bytes.size() != 3) break;
			const csbyte status = e.bytes[0] & 0xf0, chan = e.bytes[0] & 0x0f, pitch = e.bytes[1] & 0x7f;
			if(status == 0x90 && e.bytes[2] > 0)
				m_activeNoteMatrix[chan][pitch] += 1;
			else if((status == 0x80 || status == 0x90) && m_activeNoteMatrix[chan][pitch] > 0)
				m_activeNoteMatrix[chan][pitch] -= 1;
			break;
		}
		}
	}
}

void Sequencer::Write(const std::string & file)
{
	if(m_playing) StopPlaying();
	if(m_recording) StopRecording();

	std::string data;
	{
		ScopedLock k(m_lock);
		data = seqfile::write(m_events, seqfile::format_for(file));
	}
	std::ofstream out(file, std::ios::binary);
	out.write(data.data(), (std::streamsize)data.size());
	if(!out) object_error(m_obj, "Failed to write %s.", file.c_str());
	else object_post(m_obj, "Finished writing %s.", file.c_str());
}

void Sequencer::Read(const std::string & file)
{
	if(m_playing) StopPlaying();
	if(m_recording) StopRecording();

	std::ifstream in(file, std::ios::binary);
	if(!in)
	{
		object_error(m_obj, "Failed to open %s.", file.c_str());
		return;
	}
	std::stringstream ss;
	ss << in.rdbuf();

	std::vector<Event> events;
	std::string err;
	if(!seqfile::read(ss.str(), seqfile::format_for(file), events, err))
	{
		object_error(m_obj, "%s: %s", file.c_str(), err.c_str());
		return;
	}
	std::stable_sort(events.begin(), events.end(), [](const Event & a, const Event & b) { return a.time < b.time; });

	ScopedLock k(m_lock);
	m_events.swap(events);
	m_cur_event = 0;
	object_post(m_obj, "Finished reading %s.", file.c_str());
}
