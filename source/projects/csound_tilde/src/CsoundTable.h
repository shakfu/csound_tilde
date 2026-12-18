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

#ifndef _CSOUNDTABLE_H
#define _CSOUNDTABLE_H

#include "includes.h"
#include "definitions.h"
#include "csound.h"

namespace dvx {

/* Csound function tables: sound files and [buffer~]s in, [buffer~]s out.
   Call only while compiled and performing, with the CsoundObject lock held.
   A table has no channel count: a table filled from all channels holds them interleaved. */
class CsoundTable
{
public:
	CsoundTable(t_object *o, CSOUND *c) : m_obj(o), m_csound(c), m_data(nullptr), m_num(-1), m_samples(0) {}

	/* Point m_data at table `num`. False if it does not exist. */
	bool GetTable(int num);

	/* Fill table `num` from a sound file (GEN01), from offsetTime seconds, for sizeTime
	   seconds (0 = to the end). channel 0 reads all channels interleaved.
	   A missing table, or any table when resize is set, is replaced by one sized to the
	   data and normalized; otherwise the existing table is filled raw, up to its length.
	   Returns 0, -1 (file unreadable), 1 (offset past end), 2 (table not created). */
	int LoadAudioFile(const char *filename, int num, int channel, int resize, float offsetTime, float sizeTime);

	/* Copy a [buffer~] into table `num`. Positive times are seconds, negative times frames;
	   sizeTime 0 copies to the end. sourceChannel 0 copies all channels interleaved.
	   A missing table, or any table when resize is set, is created to fit.
	   Returns 0, -1 (no buffer~), 1 (offset past end), 2 (table not created). */
	int ReadBufferTilde(t_symbol *bufferSymbol, int num, int sourceChannel, int resize, float offsetTime, float sizeTime);

	/* Copy table `num` into a [buffer~], with the same time and channel conventions.
	   Returns 0, -1 (no buffer~, table or channel), 1 (offset past end). */
	int WriteBufferTilde(t_symbol *bufferSymbol, int num, int targetChannel, float offsetTime, float sizeTime);

	/* 0, 1 (no table), 2 (index out of range). */
	int Get(int num, int index, cs_float *value);
	int Set(int num, int index, cs_float value);

private:
	/* Run global orchestra code; returns its `return` value (0 on failure). */
	cs_float Eval(const std::string & code);

	t_object *m_obj;
	CSOUND *m_csound;
	cs_float *m_data; // owned by Csound
	int m_num;
	int m_samples;    // table length without the guard point
};

} // namespace dvx

#endif
