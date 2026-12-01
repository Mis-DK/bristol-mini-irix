Bristol mini for IRIX 6.5
=========================

This is a self-contained, portable build of Bristol 0.60.11's Minimoog
emulation: engine + GUI + all bitmaps and patches live in this folder.

Made by
-------
The IRIX port was made by Mis_DK.
Bristol itself (0.60.11) was written by Nick Copeland and is released
under the GPL.

Requirements
------------
IRIX 6.5 (n32) with X11 and audio (dmedia). The binaries only use the
libraries that ship with IRIX: libX11, libm, libpthread, libaudio and
libc. Nothing else needs to be installed. They are built with MIPSpro
(cc, -n32 -mips4 -O2), not gcc.

Which machines
--------------
Built and tested on an SGI O2 (RM5200, IRIX 6.5.22).
The binaries are n32 with MIPS IV code, so they will also run on other
IRIX 6.5 machines with a MIPS IV CPU: O2, Octane/Octane2, Indigo2 with
R10000, Indy with R5000, Fuel and Tezro. They will not run on MIPS III
machines (Indigo2/Indy with R4000, R4400 or R4600).
Audio goes through dmedia and has only been tested on the O2's built-in
audio.

Getting the file onto the SGI
-----------------------------
IRIX 6.5 has neither curl nor wget, and the browsers that ship with it
(Netscape and Mozilla) cannot do TLS 1.2, which GitHub requires today.
Download the file on a PC, Mac or phone and move it to the SGI with ftp,
scp, NFS or a CD:

	BristolMini-irix.tar.gz	is under Releases on GitHub

With nekoware installed (neko_curl and neko_baselibs with LibreSSL) the
SGI can fetch it itself:

	/usr/nekoware/bin/curl -LO \
	  https://github.com/Mis-DK/bristol-mini-irix/releases/download/v0.60.11-1/BristolMini-irix.tar.gz

Unpack and start
----------------
IRIX's own tar cannot unpack .gz, so it takes two steps:

	gunzip BristolMini-irix.tar.gz
	tar xf BristolMini-irix.tar
	cd BristolMini
	sh start

The folder can be anywhere (home directory, /usr/local, an NFS drive).
Close the window with the 4Dwm menu (Close or Exit). Both the GUI and the
engine are shut down, and no core files are left in the folder.

Contents
--------
	start		this start script
	bin/bristol	the engine (sound generation)
	bin/brighton	the GUI (Minimoog panel)
	share/bristol/	bitmaps and memory (patches)
	logs/		written when running (engine.log, gui.log)

Mouse and keyboard
------------------
The mouse is locked to the Bristol window, so the pointer cannot wander
onto the desktop while you play. Press F10 (or F12) to release the pointer
to the whole desktop - all notes are released at the same time. The next
click in the window locks it again.

The keys are played from the QWERTY keyboard as on the Minimoog: the
outermost white key at the left is key 0, a plays the first black key (C#)
and z the white key after it (D). The key to the left of z - < on a Danish
keyboard, \ on a US one - also plays key 0. The emulator does not pass on
the Danish <> key, so key 0 can also be played with 1.

Sound and the Release knob
--------------------------
The Release knob at the lower left of CONTROLLERS sets how long the tail
is when you let go of a key. With it at 0 the note stops the moment the
key is released - regardless of Decay and Sustain. Turn Release up and the
Decay/Sustain tail is heard as intended. That is how the Minimoog itself
behaves, not a bug in the port.

Options (environment variables)
-------------------------------
	PORT	control port, default 6006
	SCALE	window size, default 0.6 (1.0 = 1200x674)
	GAMMA	screen gamma compensation, default 1.7 (0 = off)
	RATE	sample rate, default 48000
	DISPLAY	X display, default :0.0

Example:

	PORT=6010 SCALE=0.7 sh start

The same text in Danish is in README.txt.
