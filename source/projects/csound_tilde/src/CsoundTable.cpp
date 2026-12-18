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

#include "CsoundTable.h"
#include "util.h"
#include "ext_buffer.h"
#include <algorithm>
#include <vector>

using namespace dvx;

namespace {

/* Locks a named [buffer~] for sample access; releases it on destruction. */
class BufferLock
{
public:
	BufferLock(t_object *owner, t_symbol *name) :
		m_ref(buffer_ref_new(owner, name)), m_buf(nullptr), m_samples(nullptr)
	{
		m_buf = buffer_ref_getobject(m_ref);
		if(m_buf) m_samples = buffer_locksamples(m_buf);
	}
	~BufferLock()
	{
		if(m_samples) buffer_unlocksamples(m_buf);
		object_free(m_ref);
	}
	bool ok() const { return m_samples != nullptr; }
	float *samples() const { return m_samples; }
	long frames() const { return (long)buffer_getframecount(m_buf); }
	long channels() const { return (long)buffer_getchannelcount(m_buf); }
	double sr() const { return buffer_getsamplerate(m_buf); }
	void dirty() { buffer_setdirty(m_buf); }

private:
	t_buffer_ref *m_ref;
	t_buffer_obj *m_buf;
	float *m_samples;
};

/* Positive: seconds at `sr`. Negative: frames. */
long to_frames(float t, double sr) { return t >= 0 ? (long)(t * sr) : (long)-t; }

} // namespace

cs_float CsoundTable::Eval(const std::string & code)
{
	return csoundEvalCode(m_csound, code.c_str());
}

bool CsoundTable::GetTable(int num)
{
	cs_float *table = nullptr;
	m_samples = csoundGetTable(m_csound, &table, num);
	if(m_samples < 0)
	{
		m_data = nullptr;
		m_samples = 0;
		return false;
	}
	m_data = table;
	m_num = num;
	return true;
}

int CsoundTable::LoadAudioFile(const char *filename, int num, int channel, int resize, float offsetTime, float sizeTime)
{
	if(strchr(filename, '"'))
	{
		object_error(m_obj, "Sound file names may not contain '\"': %s", filename);
		return -1;
	}
	const std::string q = std::string("\"") + filename + "\"";
	const double sr = Eval("return filesr(" + q + ")");
	const int chans = (int)Eval("return filenchnls(" + q + ")");
	if(sr <= 0 || chans <= 0)
	{
		object_error(m_obj, "Unable to open %s.", filename);
		return -1;
	}
	const long frames = (long)(Eval("return filelen(" + q + ")") * sr + 0.5);

	if(channel > chans) channel = chans;
	const long offsetFrames = (long)(offsetTime * sr);
	if(offsetFrames >= frames)
	{
		object_error(m_obj, "Offset time is greater than size of audio file.");
		return 1;
	}
	long sizeFrames = frames - offsetFrames;
	if(sizeTime > 0.0f && (long)(sizeTime * sr) < sizeFrames) sizeFrames = (long)(sizeTime * sr);
	const int width = channel > 0 ? 1 : chans;

	char code[MAX_STRING_LENGTH];
	if(!GetTable(num) || resize)
	{
		// Replace the table: a power of two plus the guard point, normalized.
		const int size = nextPowOf2((int)(sizeFrames * width)) + 1;
		snprintf(code, sizeof code, "itab ftgen %d, 0, %d, 1, %s, %f, 0, %d\nreturn itab",
			num, size, q.c_str(), offsetTime, channel);
		return Eval(code) == num && GetTable(num) ? 0 : 2;
	}

	// Fill the existing table raw: read into a scratch table, copy, free it.
	long readFrames = sizeFrames;
	if(readFrames * width > m_samples) readFrames = m_samples / width;
	if(readFrames <= 0) return 0;
	snprintf(code, sizeof code, "itab ftgen 0, 0, %ld, -1, %s, %f, 0, %d\nreturn itab",
		readFrames * width, q.c_str(), offsetTime, channel);
	const int scratch = (int)Eval(code);
	cs_float *src = nullptr;
	const int got = scratch > 0 ? csoundGetTable(m_csound, &src, scratch) : -1;
	int result = 0;
	if(got < 0 || !GetTable(num))
	{
		object_error(m_obj, "Reading audio data from %s failed.", filename);
		result = 2;
	}
	else
	{
		memset(m_data, 0, sizeof(cs_float) * m_samples);
		memcpy(m_data, src, sizeof(cs_float) * std::min<long>(got, m_samples));
	}
	if(scratch > 0)
	{
		snprintf(code, sizeof code, "ftfree %d, 0", scratch);
		Eval(code);
	}
	return result;
}

int CsoundTable::WriteBufferTilde(t_symbol *bufferSymbol, int num, int targetChannel, float offsetTime, float sizeTime)
{
	BufferLock b(m_obj, bufferSymbol);
	if(!b.ok())
	{
		object_error(m_obj, "No buffer~ with name \"%s\" exists.", bufferSymbol->s_name);
		return -1;
	}
	if(!GetTable(num))
	{
		object_error(m_obj, "Csound table #%d does not exist.", num);
		return -1;
	}
	const long nch = b.channels();
	if(targetChannel < 0 || targetChannel > nch)
	{
		object_error(m_obj, "buffer~ object %s doesn't have a channel #%d.", bufferSymbol->s_name, targetChannel);
		return -1;
	}

	const double sr = csoundGetSr(m_csound);
	const long width = targetChannel == 0 ? nch : 1;  // table holds all channels interleaved, or one
	const long tableFrames = m_samples / width;
	const long offsetFrames = to_frames(offsetTime, sr);
	long sizeFrames = to_frames(sizeTime, sr);
	if(offsetFrames >= tableFrames)
	{
		object_error(m_obj, "Offset time is greater than size of Csound table #%d.", num);
		return 1;
	}
	if(sizeFrames == 0 || offsetFrames + sizeFrames > tableFrames) sizeFrames = tableFrames - offsetFrames;
	if(sizeFrames > b.frames()) sizeFrames = b.frames();

	float *buf = b.samples();
	if(targetChannel == 0)
		for(long i = 0; i < sizeFrames * nch; i++) buf[i] = (float)m_data[i + offsetFrames * nch];
	else
		for(long i = 0; i < sizeFrames; i++) buf[i * nch + targetChannel - 1] = (float)m_data[i + offsetFrames];
	b.dirty();
	return 0;
}

int CsoundTable::ReadBufferTilde(t_symbol *bufferSymbol, int num, int sourceChannel, int resize, float offsetTime, float sizeTime)
{
	BufferLock b(m_obj, bufferSymbol);
	if(!b.ok())
	{
		object_error(m_obj, "No buffer~ with name \"%s\" exists.", bufferSymbol->s_name);
		return -1;
	}
	const long nch = b.channels(), frames = b.frames();
	if(sourceChannel < 0) sourceChannel = 0;
	if(sourceChannel > nch) sourceChannel = (int)nch;

	const long offsetFrames = to_frames(offsetTime, b.sr());
	if(offsetFrames >= frames)
	{
		object_error(m_obj, "Offset time is greater than size of buffer~ %s.", bufferSymbol->s_name);
		return 1;
	}
	long sizeFrames = to_frames(sizeTime, b.sr());
	if(sizeFrames == 0 || offsetFrames + sizeFrames > frames) sizeFrames = frames - offsetFrames;
	const long width = sourceChannel > 0 ? 1 : nch;

	if(!GetTable(num) || resize)
	{
		const int size = nextPowOf2((int)(sizeFrames * width)) + 1;
		char code[256];
		snprintf(code, sizeof code, "itab ftgen %d, 0, %d, -7, 0, %d, 0\nreturn itab", num, size, size);
		if(Eval(code) != num || !GetTable(num))
		{
			object_error(m_obj, "Could not create Csound table #%d.", num);
			return 2;
		}
	}
	if(sizeFrames * width > m_samples) sizeFrames = m_samples / width;

	const float *buf = b.samples();
	if(sourceChannel == 0)
		for(long i = 0; i < sizeFrames * nch; i++) m_data[i] = buf[i + offsetFrames * nch];
	else
		for(long i = 0; i < sizeFrames; i++) m_data[i] = buf[(i + offsetFrames) * nch + sourceChannel - 1];
	return 0;
}

int CsoundTable::Get(int num, int index, cs_float *value)
{
	if(!GetTable(num)) return 1;
	if(index < 0 || index >= m_samples) return 2;
	*value = m_data[index];
	return 0;
}

int CsoundTable::Set(int num, int index, cs_float value)
{
	if(!GetTable(num)) return 1;
	if(index < 0 || index >= m_samples) return 2;
	m_data[index] = value;
	return 0;
}
