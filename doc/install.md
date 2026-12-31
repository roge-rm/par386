# Install Par 386

[Back to the README](../README.md)

Get the ZIP for your handheld from the [latest release](https://github.com/roge-rm/par386/releases/latest).

## Windows CE and Windows Mobile

| Handheld | ZIP |
|---|---|
| HP 360LX | `Par386-hpc-sh3-0.14.2.zip` |
| HP Jornada 720, 728 or 820 | `Par386-hpc-arm-0.14.2.zip` |
| Windows Mobile | `Par386-winmobile-arm-0.14.2.zip` |

1. Copy `Par386.exe` and `Par386.dat` to a writable folder.
2. Put the course PDBs in the same folder or in a `maps` folder beside `Par386.exe`. If you have both copies, the game uses the one in `maps`.
3. Open `Par386.exe`.

When updating, replace both `Par386.exe` and `Par386.dat`. Keep `Par386.sav` (your round) and `Par386-*.cfg` (settings and records). They're beside `Par386.exe`.

## Palm OS

HotSync one PRC and at least one course PDB.

| ZIP | Palm OS | App size | Size per course |
|---|---|---:|---:|
| `Par386-0.14.2.zip` | 3.1 or newer | 1.5 MB | 0.89 to 1.75 MB |
| `Par386-small-0.14.2.zip` | 3.0 or newer | 575 KiB | 431 to 905 KiB |

Compact courses work with either app. Install one copy of each course, up to 12.

If you see **Update course**, install the current PDB. Each hole needs a terrain mesh and putting contours. The bundled courses include lie grids for quicker loading.

## SD cards on Palm OS

Copy course PDBs to `/PALM/Programs/Par386/`, `/PALM/Launcher/` or the root of the card. Leave room in handheld memory for the whole course.

On a Palm m125, put `Par386.prc` in `/PALM/Launcher/` on a FAT16 card. Open it from the card category. Leave room in handheld memory for the app.

If a large partition gives you **Can't Copy**, install the [Palm File Manager Update](https://palmdb.net/app/palm-file-manager-update) in handheld memory and run **SD Installer**. A 32 MiB FAT16 partition worked in Frond with an unpatched m125.
