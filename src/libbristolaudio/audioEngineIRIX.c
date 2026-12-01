/*
 *  Native SGI IRIX audio backend for Bristol, built on dmedia/libaudio.
 *
 *  Copyright (c) by Nick Copeland <nickycopeland@hotmail.com> 1996,2012
 *
 *
 *   This program is free software; you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation; either version 3 of the License, or
 *   (at your option) any later version.
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU General Public License for more details.
 *
 *   You should have received a copy of the GNU General Public License
 *   along with this program; if not, see <http://www.gnu.org/licenses/>.
 *
 */

/*
 * FILE:
 *	audioEngineIRIX.c
 *
 * NOTES:
 *	Replaces the OSS/ALSA device handling on an SGI O2: one AL output port,
 *	interleaved native 16 bit shorts, and alWriteFrames() blocking as the
 *	flow control. No daemon, no /dev/dsp, no host side helper.
 *
 *	Bristol is full duplex and calls audioRead() before every audioWrite(),
 *	so irixAudioRead() hands back silence of the same length instead of
 *	opening a second AL port (which would double the latency and let the two
 *	port clocks drift apart).
 *
 * CALLS:
 *	alNewConfig(), alSetSampFmt(), alSetWidth(), alSetChannels(),
 *	alSetQueueSize(), alSetParams(), alGetParams(), alOpenPort(),
 *	alWriteFrames(), alClosePort(), alFreeConfig().
 *
 *	Note: this IRIX libaudio is the older AL interface. There is no
 *	alSetFrameRate() and no alGetErrorNumber() - the sample rate is a
 *	property of the audio device, set with alSetParams(AL_DEFAULT_DEVICE,
 *	AL_RATE, alIntToFixed(rate)), and failures are reported by the AL calls
 *	themselves (negative return).
 *
 * IS CALLED BY:
 *	audioEngine.c (open/close/start/stop) and audioEngineALSA.c (write/read),
 *	via the AUDIO_IRIX bit in audioDev->siflags.
 */

#if (BRISTOL_HAS_IRIX == 1)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <dmedia/audio.h>

#include "slabrevisions.h"
#include "slabaudiodev.h"
#include "bristol.h"

/*
 * There is exactly one AL port per engine, just as Bristol has one duplexDev
 * for the main output. The engine is single threaded on the audio path.
 */
static ALport irixPort = (ALport) 0;
static ALconfig irixCfg = (ALconfig) 0;
static int irixFrames = 0;

int irixAudioOpen(duplexDev *, int, int);
int irixAudioClose(duplexDev *);
int irixAudioStart(duplexDev *);
int irixAudioStop(duplexDev *);
int irixAudioWrite(duplexDev *, char *, int);
int irixAudioRead(duplexDev *, char *, int);

static void
irixAudioShutdown(void)
{
	if (irixPort != (ALport) 0) {
		alClosePort(irixPort);
		irixPort = (ALport) 0;
	}
	if (irixCfg != (ALconfig) 0) {
		alFreeConfig(irixCfg);
		irixCfg = (ALconfig) 0;
	}
}

/*
 * The sample rate lives on the audio device, not on the port config, so it is
 * set (and read back) through alSetParams()/alGetParams().
 *
 * The device is the AL resource named "Analog" on an O2 - AL_DEFAULT_DEVICE
 * (1) is not a resource on this libaudio and alGetParams() on it fails.
 */
static int
irixAudioDevice(void)
{
	static int res = -1;

	if (res < 0) {
		res = alGetResourceByName(AL_SYSTEM, "Analog", AL_DEVICE_TYPE);
		if (res <= 0)
			res = AL_DEFAULT_DEVICE;
	}

	return(res);
}

static int
irixAudioSetRate(int rate)
{
	ALpv pv[1];
	int res = irixAudioDevice();

	pv[0].param = AL_RATE;
	pv[0].value.ll = alIntToFixed(rate);
	pv[0].sizeIn = sizeof(long long);

	if (alSetParams(res, pv, 1) < 0)
		return(-1);

	/*
	 * Read it back: the device may clamp to a rate it can actually clock.
	 */
	pv[0].param = AL_RATE;
	pv[0].value.ll = 0;
	pv[0].sizeOut = 0;
	if (alGetParams(res, pv, 1) < 0)
		return(0);

	if (alFixedToInt(pv[0].value.ll) != rate)
		printf("irixAudioOpen: device rate is %i Hz, asked for %i Hz\n",
			alFixedToInt(pv[0].value.ll), rate);

	return(0);
}

int
irixAudioOpen(duplexDev *audioDev, int device, int flags)
{
	int queue;

	(void) device;
	(void) flags;

	/*
	 * bristolAudioOpen() has already filled these in, but the engine also
	 * calls audioOpen() directly from the restart path, so keep the defaults
	 * safe rather than trusting the caller.
	 */
	if (audioDev->channels <= 0)
		audioDev->channels = 2;
	if (audioDev->writeSampleRate <= 0)
		audioDev->writeSampleRate = 48000;
	if (audioDev->samplecount <= 0)
		audioDev->samplecount = 256;

	irixAudioShutdown();

	if ((irixCfg = alNewConfig()) == (ALconfig) 0)
		goto failed;

	if (alSetSampFmt(irixCfg, AL_SAMPFMT_TWOSCOMP) < 0)
		goto failed;
	if (alSetWidth(irixCfg, AL_SAMPLE_16) < 0)
		goto failed;
	if (alSetChannels(irixCfg,
		(audioDev->channels == 1) ? AL_MONO : AL_STEREO) < 0)
		goto failed;

	/*
	 * The O2 runs one clock: setting the device rate is what actually makes
	 * 44100 and 48000 different, the port inherits it.
	 */
	if (irixAudioSetRate(audioDev->writeSampleRate) < 0) {
		printf("irixAudioOpen: alSetParams(AL_RATE, %i) failed\n",
			audioDev->writeSampleRate);
		goto failed;
	}

	/*
	 * The queue is counted in sample frames, not bytes and not periods.
	 * Eight periods is about 43 ms at 48 kHz with -count 256: enough that a
	 * GUI or disk hiccup does not crack the audio, low enough that the
	 * keyboard still feels immediate. alWriteFrames() blocks while it is full.
	 */
	queue = audioDev->samplecount * 8;
	if (queue < 1024)
		queue = 1024;
	if (alSetQueueSize(irixCfg, (long) queue) < 0)
		goto failed;

	if ((irixPort = alOpenPort("bristol", "w", irixCfg)) == (ALport) 0)
		goto failed;

	/*
	 * bristolAudioWrite() writes exactly this many bytes into fragBuf, and
	 * audioClose() bristolfrees whatever audioOpen() allocated here.
	 */
	audioDev->fragSize = audioDev->samplecount
		* (int) sizeof(short) * audioDev->channels;

	if (audioDev->fragBuf != (char *) NULL)
		bristolfree(audioDev->fragBuf);
	audioDev->fragBuf = (char *) bristolmalloc(audioDev->fragSize);
	if (audioDev->fragBuf == (char *) NULL) {
		printf("irixAudioOpen: out of memory for a %i byte fragment\n",
			audioDev->fragSize);
		goto failed;
	}
	memset(audioDev->fragBuf, 0, audioDev->fragSize);

	/*
	 * The AL port owns the device: no file descriptors, and no
	 * SNDCTL_DSP_SETTRIGGER capabilities.
	 */
	audioDev->fd = -1;
	audioDev->fd2 = -1;
	audioDev->genCaps = 0;

	irixFrames = queue;

	printf("irixAudioOpen(%i Hz, %i ch, %i frames/period, queue %i, "
		"fragSize %i)\n", audioDev->writeSampleRate, audioDev->channels,
		audioDev->samplecount, irixFrames, audioDev->fragSize);

	return(audioDev->fragSize);

failed:
	/*
	 * This AL interface has no alGetErrorNumber(); the failing call above has
	 * already been named in the log.
	 */
	printf("irixAudioOpen failed(%i Hz, %i ch, %i frames/period)\n",
		audioDev->writeSampleRate, audioDev->channels, audioDev->samplecount);
	irixAudioShutdown();
	return(-1);
}

int
irixAudioClose(duplexDev *audioDev)
{
	if (audioDev->cflags & SLAB_AUDIODBG)
		printf("irixAudioClose(%p)\n", audioDev);

	irixAudioShutdown();
	irixFrames = 0;

	if (audioDev->fragBuf != (char *) NULL) {
		bristolfree(audioDev->fragBuf);
		audioDev->fragBuf = NULL;
	}

	audioDev->fd = -1;
	audioDev->fd2 = -1;

	return(0);
}

int
irixAudioStart(duplexDev *audioDev)
{
	(void) audioDev;

	/*
	 * An AL output port starts as soon as the first frames are written, and
	 * bristolAudioStart() is called right after the preload writes, so there
	 * is nothing to do here.
	 */
	return(0);
}

int
irixAudioStop(duplexDev *audioDev)
{
	(void) audioDev;

	/*
	 * Likewise there is no trigger to clear: stopping the writes lets the
	 * port run dry.
	 */
	return(0);
}

int
irixAudioWrite(duplexDev *audioDev, char *buffer, int count)
{
	int done = 0, chunk, channels;
	short *frames;

	if (irixPort == (ALport) 0)
		return(-1);

	if ((count <= 0) || (buffer == (char *) NULL))
		return(0);

	/*
	 * Bristol counts frames here, and fragBuf holds interleaved shorts, so
	 * the byte offset is frames * bytes-per-frame.
	 */
	channels = (audioDev->channels > 0) ? audioDev->channels : 2;
	frames = (short *) buffer;

	while (done < count) {
		chunk = count - done;
		if ((irixFrames > 0) && (chunk > irixFrames))
			chunk = irixFrames;

		if (alWriteFrames(irixPort, (void *) (frames + (done * channels)),
			chunk) < 0) {
			printf("irixAudioWrite: alWriteFrames(%i) failed after %i frames\n",
				chunk, done);
			return(-1);
		}
		done += chunk;
	}

	return(0);
}

int
irixAudioRead(duplexDev *audioDev, char *buffer, int count)
{
	int channels;

	channels = (audioDev->channels > 0) ? audioDev->channels : 2;

	/*
	 * Milestone 1 is output only. Hand back silence of exactly the length the
	 * engine expects: bristolAudioRead() walks the whole fragment, so a short
	 * memset would feed it stale samples from the previous block.
	 */
	if ((buffer != (char *) NULL) && (count > 0))
		memset(buffer, 0, (size_t) count * sizeof(short) * channels);

	/*
	 * The engine expects a frame count back, and the pace comes from the
	 * blocking alWriteFrames() call above, not from this read.
	 */
	return(count);
}

#endif /* BRISTOL_HAS_IRIX */
