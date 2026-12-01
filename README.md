# BristolMini - Bristol 0.60.11 til SGI O2 / IRIX 6.5

Port af Bristol 0.60.11 til IRIX 6.5.22 paa en SGI O2 (RM5200, n32, MIPSpro).
Bristol er en samling klassiske synthesizere (Mini Moog, Prophet, Hammond m.fl.),
her pakket saa den koerer direkte paa en SGI uden Linux, JACK eller ALSA.

![Bristol mini paa IRIX 6.5-skrivebordet (SGI O2)](irix_bristol.jpg)

## Vejledninger

- [README.da.txt](README.da.txt) - dansk
- [README.en.txt](README.en.txt) - English

## Hvad ligger her

| Mappe/fil | Indhold |
|---|---|
| `src/` | Den portede Bristol 0.60.11-kilde (MIPSpro, n32), inkl. `libbristolaudio/audioEngineIRIX.c` |
| `COPYING.GPL` | GNU General Public License version 3 (fuld tekst) |

Den faerdige, koereklare pakke (`BristolMini-irix.tar.gz`) ligger under
**Releases** og indeholder `start`, `bin/bristol`, `bin/brighton` samt de
datafiler der skal bruges.

En ren IRIX 6.5 kan ikke selv hente filen fra GitHub (ingen curl/wget, og
browserne kan ikke TLS 1.2). Hent den paa en PC/Mac og flyt den over med
ftp, scp, NFS eller en CD - eller brug nekoware's curl. Se
[README.da.txt](README.da.txt) / [README.en.txt](README.en.txt).

Se vejledningerne for krav, installation og hvilke maskiner den er testet paa.

## Licens

Bristol er skrevet af Nick Copeland og udgivet under GNU General Public License,
version 3 eller senere - se `COPYING.GPL`. Denne port er derfor ogsaa GPL-3.

## Lavet af

Porten til IRIX er lavet af Mis_DK.
