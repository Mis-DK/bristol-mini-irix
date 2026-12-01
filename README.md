# BristolMini - Bristol 0.60.11 for SGI O2 / IRIX 6.5

Port of Bristol 0.60.11 to IRIX 6.5.22 on an SGI O2 (RM5200, n32, MIPSpro).
Bristol is a collection of classic synthesizers (Mini Moog, Prophet, Hammond
and others); this build runs directly on an SGI without Linux, JACK or ALSA.

![Bristol mini on the IRIX 6.5 desktop (SGI O2)](irix_bristol.jpg)

## Getting it onto a real SGI

A plain IRIX 6.5 has no curl or wget, and the browsers that ship with it
(Netscape and Mozilla) cannot do TLS 1.2, which GitHub requires today. So
download `BristolMini-irix.tar.gz` on a PC, Mac or phone and move it to the
SGI with ftp, scp, NFS or a CD.

If you have nekoware installed (`neko_curl` and `neko_baselibs` with
LibreSSL), the SGI can fetch it itself:

```
/usr/nekoware/bin/curl -LO \
  https://github.com/Mis-DK/bristol-mini-irix/releases/download/v0.60.11-1/BristolMini-irix.tar.gz
```

Then unpack and start:

```
gunzip BristolMini-irix.tar.gz
tar xf BristolMini-irix.tar
cd BristolMini
sh start
```

## Guides

- [README.en.txt](README.en.txt) - English: requirements, keyboard layout, options
- [README.da.txt](README.da.txt) - dansk

## What is here

| Path | Contents |
|---|---|
| `src/` | The ported Bristol 0.60.11 source (MIPSpro, n32), including `libbristolaudio/audioEngineIRIX.c` |
| `COPYING.GPL` | GNU General Public License version 3 (full text) |

The ready-to-run package (`BristolMini-irix.tar.gz`) is under **Releases** and
contains `start`, `bin/bristol`, `bin/brighton` and the data files they need.

## License

Bristol is written by Nick Copeland and released under the GNU General Public
License, version 3 or later - see `COPYING.GPL`. This port is therefore GPL-3
as well.

## Made by

The IRIX port was made by Mis_DK.
