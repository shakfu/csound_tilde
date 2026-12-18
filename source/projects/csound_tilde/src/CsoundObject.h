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

#ifndef _CSOUND_OBJECT_H
#define _CSOUND_OBJECT_H

#include "includes.h"
#include "definitions.h"
#include "Args.h"
#include "csound.h"
#include "channel.h"
#include "message_buffer.h"
#include "midi.h"
#include "midiout.h"
#include "PatchScripter.h"
#include "sequencer.h"
#include <atomic>
#include <thread>

typedef struct _csound t_csound;

namespace dvx {

/* The Csound side of a csound~ box. Members are public: t_csound and CsoundObject
   are one object split across C and C++. m_lock serializes every Csound API call
   with the audio thread. */
class CsoundObject
{
public:
	enum { COMPILATION_FAILURE = 0, COMPILATION_SUCCESS = 1, COMPILATION_SUCCESS_MISMATCHED_SR = 2 };

	CsoundObject(t_csound *partner);
	~CsoundObject();

	void Compile();  // (re)start Csound from m_args; recompiles once if sr must match Max
	void Perform64(double **ins, long numins, double **outs, long numouts, long frames); // audio thread
	void Rewind();
	void SetCsoundArguments(short argc, const t_atom *argv);
	void SetCurDir();  // m_path, else the patcher's folder
	void Stop();

	/* Live coding, while running. Each returns false and posts why on failure. */
	bool CompileOrc(const std::string & code);
	bool EvalCode(const std::string & code, cs_float & result);
	bool CompileCsdText(const std::string & csd);
	bool ScoreText(const std::string & score);

	bool Running() const { return m_compiled && !m_performanceFinished; }

private:
	int Compile(bool lock);   // returns COMPILATION_*
	void InstallCallbacks();  // csoundReset() clears some; call before every compile
	void JoinRenderThread();
	void RenderLoop();
	bool CheckRunning(const char *what);

public:
	CSOUND *m_csound;
	t_csound *m_x;
	t_object *m_obj;

	DEFAULT_LOCK_TYPE m_lock;
	ChannelGroup m_iChanGroup;
	ChannelGroup m_oChanGroup;
	MidiBuffer m_midiBuffer;
	MidiOutQueue m_midiOut;    // Csound's MIDI output until m_midiOutClock sends it
	void *m_midiOutClock;
	Patcher::Scripter m_scripter;
	Sequencer m_sequencer;
	message_buffer m_msg_buf;

	int m_sr;                  // Csound sr
	int m_inChans;             // Csound nchnls_i: spin frame width
	int m_outChans;            // Csound nchnls: spout frame width
	int m_ksmps;
	int m_in_index;            // frame index into spin
	int m_out_index;           // frame index into spout
	cs_float m_scale;          // 0dbfs: Max -> Csound
	cs_float m_oneDivScale;    // 1/0dbfs: Csound -> Max
	std::atomic<bool> m_compiled;
	std::atomic<bool> m_performanceFinished;
	bool m_renderingToFile;    // -o names a file: a thread renders, not the audio thread

	short m_defaultPathID;
	std::string m_defaultPath; // folder of the parent patcher
	std::string m_path;        // set by "path"

	Args m_args;

	DEFAULT_LOCK_TYPE m_textLock; // guards m_textLine
	std::string m_textLine;       // Csound output up to the next newline

	std::thread m_renderThread;
	std::atomic<bool> m_renderThreadExists;
};

} // namespace dvx

#endif
