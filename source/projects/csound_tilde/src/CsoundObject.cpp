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

#include "CsoundObject.h"
#include "csound.h"
#include "csound_type_system.h"
#include "csound~.h"
#include "util.h"
#include <algorithm>

using namespace dvx;

// Csound callbacks; host data is the CsoundObject.
static void inputValueCallback(CSOUND *csound, const char *name, void *val, const void *type);
static void outputValueCallback(CSOUND *csound, const char *name, void *val, const void *type);
static void messageCallback(CSOUND *csound, int32_t attr, const char *str);
static int32_t midiInOpenCallback(CSOUND *, void **, const char *) { return 0; }
static int32_t midiInCloseCallback(CSOUND *, void *) { return 0; }
static int32_t midiReadCallback(CSOUND *csound, void *userData, unsigned char *buf, int32_t nbytes);
static int32_t midiOutOpenCallback(CSOUND *, void **, const char *) { return 0; }
static int32_t midiOutCloseCallback(CSOUND *, void *) { return 0; }
static int32_t midiWriteCallback(CSOUND *csound, void *userData, const unsigned char *buf, int32_t nbytes);
static void midiOutTick(CsoundObject *cso);

/* invalue/outvalue pass a char buffer of this size for "S" channels. */
static const size_t INVALUE_STRING_MAX = 256;

CsoundObject::CsoundObject(t_csound *partner) :
	m_csound(csoundCreate(this, nullptr)),
	m_x(partner),
	m_obj((t_object*)partner),
	m_lock("CsoundObject"),
	m_iChanGroup(m_obj, m_csound, IN_),
	m_oChanGroup(m_obj, m_csound, OUT_),
	m_midiBuffer(m_obj),
	m_scripter(m_obj, m_iChanGroup),
	m_sequencer(m_obj, m_csound, &m_iChanGroup, &m_midiBuffer),
	m_msg_buf(m_obj),
	m_sr((int)sys_getsr()),
	m_inChans(2), m_outChans(2),
	m_ksmps(32),          // non-zero: csound_dsp64() may run before the first compile
	m_in_index(0),
	m_out_index(1000000), // larger than any vector size
	m_scale(1.0),
	m_oneDivScale(1.0),
	m_compiled(false),
	m_performanceFinished(true),
	m_renderingToFile(false),
	m_defaultPathID(path_getdefault()),
	m_args(m_obj),
	m_textLock("text"),
	m_renderThreadExists(false)
{
	if(!m_csound) throw eksepshun("csoundCreate() failed.");
	m_midiOutClock = clock_new(this, (method)midiOutTick);
	InstallCallbacks();
}

CsoundObject::~CsoundObject()
{
	JoinRenderThread();
	csoundDestroy(m_csound);
	clock_unset(m_midiOutClock); // after the last writer is gone
	object_free(m_midiOutClock);
	m_msg_buf.post();
}

void CsoundObject::InstallCallbacks()
{
	csoundSetMessageStringCallback(m_csound, messageCallback);
	csoundSetInputChannelCallback(m_csound, inputValueCallback);
	csoundSetOutputChannelCallback(m_csound, outputValueCallback);
}

void CsoundObject::JoinRenderThread()
{
	if(!m_renderThread.joinable()) return;
	m_performanceFinished = true; // RenderLoop() checks this every k-cycle
	m_renderThread.join();
}

void CsoundObject::Compile()
{
	JoinRenderThread();

	/* Stop() unbinds the channel pointers before csoundReset() frees them;
	   the output clock and "control" would otherwise write freed memory. */
	Stop();

	int result = Compile(true);

	if(result == COMPILATION_SUCCESS_MISMATCHED_SR && m_x->matchMaxSR && m_x->sr > 0)
	{
		Stop();
		if(m_x->messageOutputEnabled)
			m_msg_buf.addv(message::_NORMAL_MSG, "Recompiling with sr = %ld and ksmps = %d.", m_x->sr, m_ksmps);

		ScopedLock k(m_lock);
		m_args.RemoveSRandKR();
		m_args.AddSRandKR((int)m_x->sr, m_ksmps);
		result = Compile(false);
	}

	if(result != COMPILATION_FAILURE)
		outlet_bang(m_x->compiled_bang_outlet);
}

int CsoundObject::Compile(bool lock)
{
	int result = COMPILATION_FAILURE;

	if(!m_args.ArgListValid())
	{
		m_msg_buf.add(message::_ERROR_MSG, "Can't compile. Please provide a valid csound message first.");
		return COMPILATION_FAILURE;
	}

	m_midiBuffer.Clear();
	ScopedLock k(m_lock, lock);

	m_compiled = false;
	m_renderingToFile = m_args.RenderingToFile();

	if(m_x->messageOutputEnabled)
		m_msg_buf.add(message::_NORMAL_MSG, m_args.GetArgumentsAsString());

	InstallCallbacks();
	if(!m_renderingToFile)
	{
		csoundSetHostAudioIO(m_csound);
		csoundSetHostMIDIIO(m_csound);
	}
	csoundSetExternalMidiInOpenCallback(m_csound, midiInOpenCallback);
	csoundSetExternalMidiInCloseCallback(m_csound, midiInCloseCallback);
	csoundSetExternalMidiReadCallback(m_csound, midiReadCallback);
	csoundSetExternalMidiOutOpenCallback(m_csound, midiOutOpenCallback);
	csoundSetExternalMidiOutCloseCallback(m_csound, midiOutCloseCallback);
	csoundSetExternalMidiWriteCallback(m_csound, midiWriteCallback);

	SetCurDir();

	int err;
	if(m_args.LiveMode())
	{
		// No input files: options only, defaults from the box, then an empty engine.
		err = CSOUND_SUCCESS;
		for(const std::string & opt : m_args.Options())
			if(csoundSetOption(m_csound, opt.c_str()) != CSOUND_SUCCESS)
				m_msg_buf.addv(message::_ERROR_MSG, "Unknown csound option: %s", opt.c_str());
		char opt[64];
		if(!m_args.HasOption("-r") && !m_args.HasOption("--sample-rate"))
		{
			snprintf(opt, sizeof opt, "--sample-rate=%ld", m_x->sr > 0 ? m_x->sr : (long)DEFAULT_SAMPLE_RATE);
			csoundSetOption(m_csound, opt);
		}
		if(!m_args.HasOption("-k") && !m_args.HasOption("--control-rate") && !m_args.HasOption("--ksmps"))
			csoundSetOption(m_csound, "--ksmps=32");
		if(!m_args.HasOption("--nchnls="))
		{
			snprintf(opt, sizeof opt, "--nchnls=%ld", m_x->numOutSignals);
			csoundSetOption(m_csound, opt);
		}
		if(!m_args.HasOption("--nchnls_i"))
		{
			snprintf(opt, sizeof opt, "--nchnls_i=%ld", m_x->numInSignals);
			csoundSetOption(m_csound, opt);
		}
		if(!m_args.HasOption("--0dbfs"))
			csoundSetOption(m_csound, "--0dbfs=1");
	}
	else
	{
		err = csoundCompile(m_csound, m_args.NumArgs(), (const char**)m_args.GetArray());
		if(err != CSOUND_SUCCESS) m_msg_buf.add(message::_ERROR_MSG, "csoundCompile() failed.");
	}
	if(err == CSOUND_SUCCESS && (err = csoundStart(m_csound)) != CSOUND_SUCCESS)
		m_msg_buf.add(message::_ERROR_MSG, "csoundStart() failed.");
	if(err != CSOUND_SUCCESS) return COMPILATION_FAILURE;

	result = COMPILATION_SUCCESS;
	m_outChans = (int)csoundGetChannels(m_csound, 0);
	m_inChans = (int)csoundGetChannels(m_csound, 1);
	m_ksmps = (int)csoundGetKsmps(m_csound);
	m_x->evenlyDivisible = (m_x->vectorSize % m_ksmps == 0);
	m_compiled = true;
	m_in_index = 0;
	m_out_index = 1000000;
	m_performanceFinished = false;
	m_sr = (int)csoundGetSr(m_csound);
	m_sequencer.SetSR(m_sr);

	// A render to file keeps the csd's sr: Max does not drive it.
	if(m_x->sr != m_sr && !m_renderingToFile)
	{
		result = COMPILATION_SUCCESS_MISMATCHED_SR;
		if(!m_x->matchMaxSR && m_x->messageOutputEnabled)
			m_msg_buf.addv(message::_WARNING_MSG, "Max sr (%ld) != Csound sr (%d)", m_x->sr, m_sr);
	}

	m_scale = csoundGet0dBFS(m_csound);
	m_oneDivScale = 1.0 / m_scale;

	if(m_inChans != m_x->numInSignals)
		m_msg_buf.addv(message::_WARNING_MSG, "# of Csound input channels (%d) != # of signal inlets (%ld).", m_inChans, m_x->numInSignals);
	if(m_outChans != m_x->numOutSignals)
		m_msg_buf.addv(message::_WARNING_MSG, "# of Csound output channels (%d) != # of signal outlets (%ld).", m_outChans, m_x->numOutSignals);

	// With DSP off, run one silent k-cycle so score f-statements create their tables.
	if(!sys_getdspstate() && !m_x->bypass && !m_renderingToFile)
	{
		m_iChanGroup.GetPtrs();
		memset(csoundGetSpin(m_csound), 0, sizeof(cs_float) * m_ksmps * m_inChans);
		m_performanceFinished = csoundPerformKsmps(m_csound) != 0;
	}

	m_iChanGroup.GetPtrs();
	m_oChanGroup.GetPtrs();

	if(m_renderingToFile)
	{
		m_renderThreadExists = true;
		m_renderThread = std::thread(&CsoundObject::RenderLoop, this);
	}
	return result;
}

void CsoundObject::Perform64(double **ins, long numins, double **outs, long numouts, long frames)
{
	ScopedLock k(m_lock);

	if(!m_compiled || m_renderingToFile || m_performanceFinished) return;

	cs_float *csIn = csoundGetSpin(m_csound);
	const cs_float *csOut = csoundGetSpout(m_csound);
	const int inCopy = (int)std::min<long>(numins, m_inChans);
	const int outCopy = (int)std::min<long>(numouts, m_outChans);
	int i, j, chan, frame;

	if(m_x->evenlyDivisible)
	{
		/* ksmps divides the vector size: fill spin, perform when full, and copy
		   spout out in the same vector. Latency 0. */
		j = 0;
		for(i=0; i<frames && !m_performanceFinished; i++)
		{
			frame = m_in_index * m_inChans;
			for(chan=0; chan<inCopy; chan++)
				csIn[frame + chan] = (cs_float)ins[chan][i] * m_scale;

			if(++m_in_index == m_ksmps)
			{
				m_performanceFinished = csoundPerformKsmps(m_csound) != 0;
				m_in_index = 0;
				m_out_index = 0;
			}

			while(m_out_index < m_ksmps && j < frames)
			{
				frame = m_out_index * m_outChans;
				for(chan=0; chan<outCopy; chan++)
					outs[chan][j] = (double)(csOut[frame + chan] * m_oneDivScale);
				++j;
				++m_out_index;
			}
		}
	}
	else
	{
		/* Per frame: perform when spin is full, then copy one frame each way. Latency ksmps. */
		for(i=0; i<frames && !m_performanceFinished; i++)
		{
			if(m_in_index == m_ksmps)
			{
				m_performanceFinished = csoundPerformKsmps(m_csound) != 0;
				m_in_index = 0;
			}
			frame = m_in_index * m_inChans;
			for(chan=0; chan<inCopy; chan++)
				csIn[frame + chan] = (cs_float)ins[chan][i] * m_scale;

			frame = m_in_index * m_outChans;
			for(chan=0; chan<outCopy; chan++)
				outs[chan][i] = (double)(csOut[frame + chan] * m_oneDivScale);

			++m_in_index;
		}
	}

	if(m_performanceFinished)
	{
		m_iChanGroup.ClearPtrs();
		m_oChanGroup.ClearPtrs();
		defer_low(m_obj, (method)csound_sendPerfDoneBang, NULL, 0, NULL);
	}
}

void CsoundObject::Rewind()
{
	ScopedLock k(m_lock);

	if(!m_compiled) return;
	csoundSetScoreOffsetSeconds(m_csound, 0);
	csoundRewindScore(m_csound);
	csoundSetScorePending(m_csound, 1);
	m_performanceFinished = false;
}

void CsoundObject::SetCsoundArguments(short argc, const t_atom *argv)
{
	ScopedLock k(m_lock);
	m_args.SetCsoundArguments(argc,argv,m_path,m_defaultPath);
}

void CsoundObject::SetCurDir()
{
	if(m_path.size()) change_directory(m_obj, m_path.c_str());
	else if(m_defaultPath.size()) change_directory(m_obj, m_defaultPath.c_str());
}

void CsoundObject::Stop()
{
	m_iChanGroup.ClearPtrs();
	m_oChanGroup.ClearPtrs();
	{
		ScopedLock k(m_lock);
		csoundReset(m_csound);
		m_compiled = false;
		m_performanceFinished = true;
	}
	// Outlets outside locked zones, and only from the main thread.
	if(systhread_ismainthread())
		csound_sendPerfDoneBang(m_x, NULL, 0, NULL);
	else
		defer_low(m_obj, (method)csound_sendPerfDoneBang, NULL, 0, NULL);
}

bool CsoundObject::CheckRunning(const char *what)
{
	if(Running()) return true;
	object_error(m_obj, "%s: Csound is not running.", what);
	return false;
}

bool CsoundObject::CompileOrc(const std::string & code)
{
	if(!CheckRunning("orc")) return false;
	int err;
	{
		ScopedLock k(m_lock);
		err = csoundCompileOrc(m_csound, code.c_str(), 0);
		if(!err) { m_iChanGroup.GetPtrs(); m_oChanGroup.GetPtrs(); }
	}
	if(err) object_error(m_obj, "orc: compilation failed (%d).", err);
	return err == 0;
}

bool CsoundObject::EvalCode(const std::string & code, cs_float & result)
{
	if(!CheckRunning("evalcode")) return false;
	ScopedLock k(m_lock);
	result = csoundEvalCode(m_csound, code.c_str());
	return true;
}

bool CsoundObject::CompileCsdText(const std::string & csd)
{
	if(!CheckRunning("csd")) return false;
	int err;
	{
		ScopedLock k(m_lock);
		err = csoundCompileCSD(m_csound, csd.c_str(), 1, 0);
		if(!err) { m_iChanGroup.GetPtrs(); m_oChanGroup.GetPtrs(); }
	}
	if(err) object_error(m_obj, "csd: compilation failed (%d).", err);
	return err == 0;
}

bool CsoundObject::ScoreText(const std::string & score)
{
	if(!CheckRunning("score")) return false;
	ScopedLock k(m_lock);
	csoundEventString(m_csound, score.c_str(), 0);
	return true;
}

void CsoundObject::RenderLoop()
{
	Sequencer &seq = m_sequencer;
	bool firstPass = true;
	bool inStoppageTime = false;
	int stoppageCounter = 0;
	const int stoppageTime = DEFAULT_STOPPAGE_TIME * m_sr;

	seq.StopRecording();
	seq.StopPlaying(); // resets time to 0

	for(;;)
	{
		ScopedLock k(m_lock);
		if(m_performanceFinished) break;
		if(firstPass)
		{
			firstPass = false;
			seq.SampleBasedTimerCallback(); // time-0 events
		}
		m_performanceFinished = csoundPerformKsmps(m_csound) != 0;
		seq.AdvanceSampleCount(m_ksmps);
		// Once the sequence ends, render DEFAULT_STOPPAGE_TIME seconds more.
		if(!inStoppageTime && !seq.Playing())
		{
			inStoppageTime = true;
			stoppageCounter = 0;
		}
		if(inStoppageTime)
		{
			stoppageCounter += m_ksmps;
			if(stoppageCounter >= stoppageTime) m_performanceFinished = true;
		}
	}
	m_renderThreadExists = false;
	Stop();
}

//----------------------------------------------------------------------------------------------------------

static bool isStringType(const void *type)
{
	const CS_TYPE *t = (const CS_TYPE *)type;
	return t && t->varTypeName && strcmp(t->varTypeName, "S") == 0;
}

static void inputValueCallback(CSOUND *csound, const char *name, void *val, const void *type)
{
	CsoundObject *cso = (CsoundObject *) csoundGetHostData(csound);
	if(!cso->m_x->input) return;
	if(isStringType(type))
	{
		std::string s;
		cso->m_iChanGroup.GetString(name, s);
		strncpy((char*)val, s.c_str(), INVALUE_STRING_MAX - 1);
		((char*)val)[INVALUE_STRING_MAX - 1] = '\0';
	}
	else
		cso->m_iChanGroup.GetVal(name, (cs_float*)val);
}

static void outputValueCallback(CSOUND *csound, const char *name, void *val, const void *type)
{
	CsoundObject *cso = (CsoundObject *) csoundGetHostData(csound);
	if(!cso->m_x->output) return;
	if(isStringType(type))
		cso->m_oChanGroup.SetVal(name, CSOUND_OUTPUT_CHANNEL | CSOUND_STRING_CHANNEL, (const char*)val);
	else
		cso->m_oChanGroup.SetVal(name, CSOUND_OUTPUT_CHANNEL | CSOUND_CONTROL_CHANNEL, *(cs_float*)val);
}

/* Buffers Csound output by line; m_msg_buf posts it from the main thread
   (posting inside a Csound callback can hang). */
static void messageCallback(CSOUND *csound, int32_t attr, const char *str)
{
	CsoundObject *cso = (CsoundObject *) csoundGetHostData(csound);
	if(!cso || !cso->m_x->messageOutputEnabled || !str) return;

	ScopedLock k(cso->m_textLock);
	std::string & line = cso->m_textLine;
	for(const char *p = str; *p; ++p)
	{
		if(*p == '\n')
		{
			cso->m_msg_buf.add(message::_NORMAL_MSG, line);
			line.clear();
		}
		else if(line.size() < MAX_STRING_LENGTH)
			line += *p == '\t' ? ' ' : *p;
	}
}

/* Reads whole messages (at most nbytes) from the MidiBuffer. */
static int32_t midiReadCallback(CSOUND *csound, void *userData, unsigned char *buf, int32_t nbytes)
{
	CsoundObject *cso = (CsoundObject *) csoundGetHostData(csound);
	MidiBuffer *mb = &cso->m_midiBuffer;
	Sequencer *seq = &cso->m_sequencer;
	int bytesLeft = nbytes, bytesRead = 0, msg_size;

	while(bytesLeft && (msg_size = mb->DequeueCompleteMessage(&buf[bytesRead], bytesLeft)) != 0)
	{
		if(seq->Recording()) seq->AddMIDIEvent(&buf[bytesRead], msg_size, true);
		if(0xB0 == (buf[bytesRead] & 0xf0))
			seq->UpdateCtrlMatrix(buf[bytesRead] & 0x0f, buf[bytesRead + 1] & 0x7f, buf[bytesRead + 2] & 0x7f);
		bytesRead += msg_size;
		bytesLeft -= msg_size;
	}
	return bytesRead;
}

static int32_t midiWriteCallback(CSOUND *csound, void *userData, const unsigned char *buf, int32_t nbytes)
{
	CsoundObject *cso = (CsoundObject *) csoundGetHostData(csound);
	// Csound's thread may not call outlets: queue the bytes and send them from a clock.
	if(!cso->m_midiOut.Push(buf, (size_t)nbytes))
		cso->m_msg_buf.addv(message::_WARNING_MSG, "MIDI output queue full; %d bytes dropped.", (int)nbytes);
	clock_delay(cso->m_midiOutClock, 0);
	return nbytes;
}

/* Scheduler thread: send the queued MIDI bytes. */
static void midiOutTick(CsoundObject *cso)
{
	uint8_t buf[256];
	size_t n;
	while((n = cso->m_midiOut.Pop(buf, sizeof buf)) > 0)
		for(size_t i = 0; i < n; i++) outlet_int(cso->m_x->midi_outlet, (t_atom_long)buf[i]);
}
