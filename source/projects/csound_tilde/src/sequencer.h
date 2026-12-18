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

#ifndef _SEQUENCER_H
#define _SEQUENCER_H

#include "includes.h"
#include "definitions.h"
#include "csound.h"
#include "channel.h"
#include "midi.h"
#include "seqfile.h"
#include <vector>

namespace dvx {

#define TICK_RESOLUTION 480      // ticks per beat
#define MIN_BPM 20
#define MAX_BPM 500
#define DEFAULT_BPM 120.0
#define MAX_TIME 3456000         // TICK_RESOLUTION * 120 bpm * 60 minutes

/* Records and plays back score events, control/string channel changes and MIDI. */
class Sequencer
{
public:
	Sequencer(t_object *o, CSOUND *c, ChannelGroup *g, MidiBuffer *m);
	~Sequencer();

	bool AddCsoundEvent(const char *buf, bool lock);
	bool AddControlEvent(const std::string &name, cs_float value, bool lock);
	bool AddStringEvent(const std::string &name, const char *str, bool lock);
	bool AddMIDIEvent(const csbyte *buf, int nBytes, bool lock);
	void ProcessEvents(); // Play events due at the current time.

	void AdvanceSampleCount(int n);
	void SampleBasedTimerCallback();
	void SetBPM(float bpm);
	inline void SetSR(int sr) { m_sr = sr; }
	void StartRecording();
	void StopRecording();
	void StartPlaying();
	void StopPlaying();
	inline bool Playing() const { return m_playing; }
	inline bool Recording() const { return m_recording; }

	/* No bounds check. */
	inline void UpdateCtrlMatrix(csbyte chan, csbyte ctrl, csbyte val) { m_ctrlMatrix[chan][ctrl] = val; }

	/* Format from the extension: .json, .xml, else binary. Main thread only. */
	void Write(const std::string & file);
	void Read(const std::string & file);

	friend void Sequencer_TimerCallback(Sequencer *s);

private:
	int AdvanceTicks();
	float CalcMsPerTick(float bpm);
	void Insert(Event && e); // keeps m_events ordered by time, stable

	t_object *m_obj;
	std::vector<Event> m_events; // ordered by time
	size_t m_cur_event;          // next event to play
	CSOUND *m_csound;
	ChannelGroup *m_inChannelGroup;
	MidiBuffer *m_midiInputBuffer;
	DEFAULT_LOCK_TYPE m_lock;

	int m_time;             // current time in ticks
	int m_timerRes;         // Max clock interval (ms)
	int m_nticks;           // ticks generated in one timer interrupt
	int m_fticks;           // fractional tick accumulator
	int m_nSamples;         // ms * sr accumulator for non-realtime rendering
	int m_sr;               // Csound sr
	float m_bpm;
	float m_ms_per_tick;
	long m_microSecPerBeat;
	volatile bool m_playing;
	volatile bool m_recording;
	void *m_max_clock;

	csbyte m_ctrlMatrix[16][128];
	csbyte m_activeNoteMatrix[16][128];
};

void Sequencer_TimerCallback(Sequencer *s);

} // namespace dvx

#endif
