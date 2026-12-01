Bristol mini til IRIX 6.5
========================

Dette er en selvstaendig, portabel udgave af Bristol 0.60.11's Minimoog-
emulering: motor + GUI + alle bitmaps og patches ligger i denne mappe.

Lavet af
--------
Porten til IRIX er lavet af Mis_DK.
Bristol selv (0.60.11) er skrevet af Nick Copeland og udgivet under GPL.

Krav
----
IRIX 6.5 (n32) med X11 og lyd (dmedia). Binaererne bruger kun de
biblioteker der er standard paa IRIX: libX11, libm, libpthread, libaudio
og libc. Der skal ikke installeres noget andet. De er bygget med MIPSpro
(cc, -n32 -mips4 -O2), ikke gcc.

Hvilke maskiner
---------------
Bygget og testet paa SGI O2 (RM5200, IRIX 6.5.22).
Binaererne er n32 med MIPS IV-kode, saa de kan ogsaa koere paa andre
IRIX 6.5-maskiner med MIPS IV-CPU: O2, Octane/Octane2, Indigo2 med
R10000, Indy med R5000, Fuel og Tezro. Paa MIPS III-maskiner
(Indigo2/Indy med R4000, R4400 eller R4600) kan de ikke koere.
Lyden gaar gennem dmedia og er kun testet paa O2's indbyggede lyd.

Hente filen over paa SGIn
-------------------------
IRIX 6.5 har hverken curl eller wget, og de browsere der foelger med
(Netscape og Mozilla) kan ikke TLS 1.2, som GitHub kraever i dag. Hent
derfor filen paa en PC, Mac eller telefon, og flyt den over paa SGIn med
ftp, scp, NFS eller en CD:

	BristolMini-irix.tar.gz	ligger under Releases paa GitHub

Har du nekoware installeret (neko_curl og neko_baselibs med LibreSSL),
kan SGIn ogsaa hente den selv:

	/usr/nekoware/bin/curl -LO \
	  https://github.com/Mis-DK/bristol-mini-irix/releases/download/v0.60.11-1/BristolMini-irix.tar.gz

Pakke ud og start
-----------------
IRIX' eget tar kan ikke pakke .gz ud, saa det goeres i to trin:

	gunzip BristolMini-irix.tar.gz
	tar xf BristolMini-irix.tar
	cd BristolMini
	sh start

Mappen kan ligge hvor du vil (hjemmekatalog, /usr/local, et NFS-drev).
Vinduet lukkes med 4Dwm-menuen (Close eller Exit). Baade GUI og motor
afsluttes, og der skrives ingen core-filer i mappen.

Indhold
-------
	start		denne startfil
	bin/bristol	motoren (lydgenerering)
	bin/brighton	GUI'et (Minimoog-panelet)
	share/bristol/	bitmaps og hukommelse (patches)
	logs/		skrives ved koersel (engine.log, gui.log)

Mus og tastatur
---------------
Musen laases til Bristol-vinduet, saa markoeren ikke kan forsvinde ind over
skrivebordet, mens du spiller. Tryk F10 (eller F12) for at slippe markoeren
til hele skrivebordet - alle toner slippes samtidig. Naeste klik i vinduet
laaser den igen.

Tangenterne spilles med tastaturet som paa Minimoogen: den yderste hvide
tangent til venstre er tangent 0, a spiller den foerste sorte tangent (C#)
og z den hvide tangent efter den (D). Tasten til venstre for z - < paa et
dansk tastatur, \ paa et amerikansk - spiller ogsaa tangent 0. Emulatoren
videresender ikke den danske <>-tast, saa tangent 0 kan desuden spilles
med 1.

Lyden og Release-kontakten
--------------------------
Release-kontakten nederst til venstre i CONTROLLERS bestemmer, hvor langt
efterslaebet er, naar du slipper en tangent. Staar den i 0, stopper tonen i
det oejeblik tangenten slippes - uanset Decay og Sustain. Skru Release op,
saa hoeres Decay-/Sustain-halen som den skal. Det er Minimoogens egen
opfyldelse, ikke en fejl i porten.

Indstillinger (miljoevariabler)
-------------------------------
	PORT	control-port, default 6006
	SCALE	vinduesstoerrelse, default 0.6 (1.0 = 1200x674)
	GAMMA	skaermkompensation, default 1.7 (0 = slaa fra)
	RATE	samplerate, default 48000
	DISPLAY	X-display, default :0.0

Eksempel:

	PORT=6010 SCALE=0.7 sh start

Samme tekst paa engelsk staar i README.en.txt.
