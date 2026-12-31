# Par 386

Par 386 is a golf game for Palm OS, Windows CE and Windows Mobile in the style of early ’90s PC golf games. Pick a club, aim down the fairway and time a three-click swing. Follow the ball in the 3D view or on the overhead map, then read the slope on the green and putt out.

Play twelve courses, take turns with up to four players or play against computer golfers. There are two-round tournaments, a driving range and a practice green. Leave a round and pick it up again from the clubhouse.

Enjoy,<br>
Dan

<p align="center"><img src="doc/images/gameplay.gif" width="320" alt="A 238-yard drive, wedge approach and 20-foot birdie putt on the first hole at Coral Keys" /></p>

A 20-foot putt for birdie on the first hole at Coral Keys.

[Quick start](#quick-start) · [Devices](#supported-devices) · [Install](#install-the-game) · [Play a round](#play-a-round) · [Games and practice](#games-and-practice) · [Controls](#controls) · [Screenshots](#screenshots) · [Build from source](#build-from-source)

## Quick start

1. Choose the ZIP for your handheld from the [releases](https://github.com/roge-rm/par386/releases) or [build it from source](#build-from-source).
2. [Install the game](#install-the-game) and at least one course PDB.
3. [Play a round](#play-a-round) from **Courses**.

## Supported devices

| App | System | Screens |
|---|---|---|
| Regular | Palm OS 3.1 or newer | 1-bit monochrome, 2-bit and 4-bit greyscale, and 8-bit and 16-bit colour |
| Small | Palm OS 3.0 or newer | 160×160 monochrome and greyscale |
| `hpc-sh3` | Windows CE 2.0, HP 360LX | 640×240 greyscale |
| `hpc-arm` | Windows CE 2.11 or 3.0, HP Jornada 720, 728 and 820 | 640×240 and 640×480 colour |
| `winmobile-arm` | Windows Mobile 2003 through 6.5, ARM touchscreen | QVGA and VGA, portrait and landscape |

Frond checks covered the Palm III, IIIx, IIIxe, m125, Tungsten TX, Zire 72, Sony CLIÉ and AlphaSmart Dana. Windows checks in Frond covered the 360LX, Jornada 720, 728 and 820, Pocket PC 2003 SE and Windows Mobile 5 and 6.5. Hardware checks are still due.

- The Carrig Head title and menus fill tall and landscape colour screens. In landscape, the bottom bar also shows hazards or round standings, and the swing meter uses the full width.
- Older Palms and the small app play tones. The regular app plays samples for the strike, landing, splash and cup on Palm OS 5 devices with sound streams. **Settings → Sound** has **On**, **Effects** and **Off**.
- Putting contours work on all displays. 68k Palms use compact meshes. On the TX, the regular app uses ARM code for detailed meshes and colour conversion.
- On the Dana (560×160), tap the side map to aim and follow the ball there. **Map** opens a larger view. The course picker puts the preview beside the list. Round setup puts players beside the tee and hole choices. The 18-hole card shows both nines.

## Install the game

### Windows CE and Windows Mobile

Copy `Par386.exe` and `Par386.dat` to a writable folder. Put one or more course PDBs beside them. The game also looks in a `maps` folder beside `Par386.exe`. If a course is in both places, the copy in `maps` takes precedence.

Open `Par386.exe`. The game keeps your round in `Par386.sav` and settings and records in `Par386-*.cfg` beside the executable. Keep these files when updating.

Use `Par386-hpc-sh3-0.14.1.zip` for the 360LX, `Par386-hpc-arm-0.14.1.zip` for the Jornada 720, 728 or 820 and `Par386-winmobile-arm-0.14.1.zip` for Windows Mobile.

On the 360LX and Jornadas the map and controls sit beside the course as on the Dana. Open **Map** and use **Near** or **Hole** to zoom. **Aim** shows the distance to your target.

### Palm OS

HotSync one PRC and at least one course PDB from the [latest release](https://github.com/roge-rm/par386/releases/latest).

| ZIP | Palm OS | App size | Size per course |
|---|---|---:|---:|
| `Par386-0.14.1.zip` | 3.1 or newer | 1.5 MB | 0.89 to 1.75 MB |
| `Par386-small-0.14.1.zip` | 3.0 or newer | 574 KiB | 431 to 905 KiB |

Compact courses work with either app. Install one version of each course. The picker holds up to 12.

If you see **Update course**, install the current PDB. Each hole needs a terrain mesh and putting contours. The bundled courses also have lie grids for quicker loading.

### SD cards

Copy course PDBs to `/PALM/Programs/Par386/`, `/PALM/Launcher/` or the root of the card. Leave room in handheld memory for the whole course.

On a Palm m125, put `Par386.prc` in `/PALM/Launcher/` on a FAT16 card. Open it from the card category. Leave room in handheld memory for the app.

If a large partition gives you **Can't Copy**, install the [Palm File Manager Update](https://palmdb.net/app/palm-file-manager-update) in handheld memory and run **SD Installer**. A 32 MiB FAT16 partition worked in Frond with an unpatched m125.

## Play a round

The list starts with Fern Hollow, an 18-hole par-3 course. For a quick round, choose **Front 9**. Use **More** to see the next page. Granite Ridge, the championship course, comes last.

1. Pick a course under **Courses**. Choose **Play a round**.
2. Pick a game and set the player slots. Choose **Tee off**.
3. Tap the view to aim. The aim mark fades after a moment. Tap the club to change it.
4. Tap **Swing**, tap again for power, then tap as the marker comes back to the snap line. An early or late snap sends the shot off line.
5. On the green, tap **Putt**, then tap again for power. The cup mark accounts for green speed and slope.

| Course | Par | Back tees (yd) | Setting |
|---|---:|---:|---|
| Fern Hollow | 54 | 2,655 | Wooded valley |
| Auld Kirk | 72 | 6,889 | Scottish links |
| Banksia Heath | 72 | 6,679 | Australian sandbelt |
| Bracken Mere | 72 | 6,502 | English heathland |
| Carrig Head | 72 | 6,668 | Irish clifftops |
| Cascade Springs | 72 | 6,686 | Canadian Rockies |
| Coral Keys | 71 | 6,361 | Tropical islands with strong winds and carries over water |
| Crocodile Bend | 72 | 6,659 | South African bush |
| Falesia Grove | 72 | 6,526 | Algarve hills |
| Saffron Dunes | 72 | 6,538 | Gulf desert |
| Sakura Bay | 72 | 6,616 | Japanese seaside |
| Granite Ridge | 73 | 7,493 | Rocky ridges, narrow approaches and fast greens |

On standard layouts, **Settings → Shot view** switches between the map and 3D view during shots.

The game saves when you leave a round. Pick **Continue round** to carry on.

In **Player**, set a name of up to eight characters for the first human player. **Aa** switches case. **Edit Character** changes their gender, handedness, skin colour and clothes. The preview updates as you make changes.

## Games and practice

Set each slot to Human, a computer golfer (**Easy**, **Fair**, **Good** or **Pro**) or **Off**. The computer makes more mistakes on lower levels. **CPU: Quick** shows where the shot ended. **CPU: Full** shows the whole shot. Tap or press any key to skip ahead.

On an 18-hole course, **Holes** offers **All 18**, **Front 9** and **Back 9**. Each tee and hole set has its own record. Tournaments use the whole course.

| Game | Players | Scoring |
|---|---|---|
| Stroke play | 1 to 4 | Fewest strokes |
| Match play | 2 | Win, lose or halve each hole. A lead greater than the holes left ends the match (3 & 2, for example) |
| Skins | 2 to 4 | The lowest score wins the skin. A tie carries it to the next hole |
| Best ball | 4 | P1 and P2 play P3 and P4. Use each side's better score |
| Tournament | 1 to 4 | Two rounds of stroke play against eight computer golfers. The card and hole result show the running total. Setup shows your best finish after two rounds |

**Gimmies: 2 ft** gives short putts and counts the stroke. **Hole out** makes you play them. This applies to new rounds.

The driving range starts each ball on the first par 5 tee. Putting practice moves the ball around the first green. Toggle **Repeat** with the pen or Scorecard button to stay in one spot.

**Courses** shows your best score under the course picture. The game keeps up to 36 course, tee and hole-set records from human rounds. A new record replaces the oldest when the list is full.

On the final card, **Stats** or Scorecard shows fairways hit, greens in regulation, putts and penalties. **Next** shows the other players. Gimmies count as putts.

## Controls

**Settings → Layout** puts Swing and Putt on the left or right. On the Dana, it swaps the map and controls.

On Palm OS the game uses the four app buttons during play. Press Home (Applications) to leave.

**Shape** resets after each shot. Draw, fade, high and low work with any club except the putter. Punch starts at the 3 iron, open at the 9 iron.

### Palm IIIx and other Palms with app buttons

| Button | What it does |
|---|---|
| Date Book (1st app button) | Start swing, power, snap. Select in menus |
| Address (2nd) | Map, and back |
| To Do (3rd) | Scorecard, and back |
| Memo (4th) | Next shot shape |
| Scroll up and down | Change club, move in menus |
| Menu | Back to the clubhouse |

### 5-way (Tungsten, Zire 72, Treo and the like)

| Key | What it does |
|---|---|
| Left and right | Aim |
| Up and down | Change club |
| Centre | Start swing, power, snap |
| App buttons | 2nd Map, 3rd Scorecard, 4th Shape |

On the map, Left and Right move the target in 5° steps. Up opens **Book**. The arrow shows which way the wind is blowing. Centre or Map goes back to the scene.

### Sony CLIÉ Jog Dial

| Control | What it does |
|---|---|
| Turn up and down | Change club, move in menus |
| Press | Start swing, power, snap |
| Back | Back to the clubhouse |
| App buttons | As on the IIIx |

### Pen

| Tap | What it does |
|---|---|
| Club | Open the club picker. On the green, only the putter is available |
| Shape | Next shot shape |
| Map | Tap a target to aim and see the yardage. **Near** zooms in. **Hole** zooms out. **Back** keeps the target |
| Book (on the map) | Yards to the near and far edges of hazards on your line. A `+` means there's no far edge shown |
| Card (on the map) | Scorecard |

### Keyboard

| Action | AlphaSmart Dana | Windows CE and Windows Mobile |
|---|---|---|
| Aim | Left and Right | Left and Right |
| Change club | Up and Down | Up and Down |
| Swing or select | Enter | Enter or Space |
| Scorecard | C or S | C or S |
| Map | Any other letter | M |
| Next shot shape | Tap Shape | H |
| Back | Backspace | Backspace or Escape |

## Screenshots

### Palm OS

| Tungsten TX | Character | Settings |
|---|---|---|
| <img src="doc/images/tx-title.png" width="160" alt="The title screen above the coast at Carrig Head" /> | <img src="doc/images/tx-character.png" width="160" alt="Outfit choices and a golfer preview" /> | <img src="doc/images/tx-layout.png" width="160" alt="3D shot view, hole out and right layout selected" /> |

Coral Keys in the TX portrait layout.

| Tee | Drive | Green | Birdie |
|---|---|---|---|
| <img src="doc/images/tx-tee.png" width="160" alt="A 354-yard shot to the pin with water on the right" /> | <img src="doc/images/tx-flight.png" width="160" alt="Ball in flight above the palms" /> | <img src="doc/images/tx-green.png" width="160" alt="The 20-foot putt and slope grid" /> | <img src="doc/images/tx-result.png" width="160" alt="In the cup in three shots" /> |

| Palm IIIx | Sony CLIÉ TG50 |
|---|---|
| <img src="doc/images/iiix-green.png" width="160" alt="A 15-foot putt at Carrig Head on the 160×160 display" /> | <img src="doc/images/tg50-courses.png" width="160" alt="Granite Ridge selected on the last page of courses" /> |

| AlphaSmart Dana |
|---|
| <img src="doc/images/dana-courses.png" width="560" alt="Course list with a preview of Fern Hollow" /> |

| Carrig Head on the Dana |
|---|
| <img src="doc/images/dana-tee.png" width="560" alt="A 9 iron on the 11th tee with the map and shot controls on either side" /> |

### Windows CE and Windows Mobile

| HP 360LX |
|---|
| <img src="doc/images/360lx-tee.png" width="640" alt="First Light at Fern Hollow above the Windows CE taskbar" /> |

| Hole map |
|---|
| <img src="doc/images/360lx-map.png" width="640" alt="The whole hole with an 87-yard aim point and outlined flag" /> |

| Swing meter |
|---|
| <img src="doc/images/360lx-snap.png" width="640" alt="The marker returning to the snap line at 68% power" /> |

| Putting practice |
|---|
| <img src="doc/images/360lx-green.png" width="640" alt="Controls on the left with the pace mark for a 24-foot putt" /> |

| HP Jornada 720 |
|---|
| <img src="doc/images/720-tee.png" width="640" alt="First tee at Granite Ridge with the map to the left and driver selected" /> |

| HP Jornada 820 |
|---|
| <img src="doc/images/820-tee.png" width="640" alt="The first tee at Coral Keys with a 30 mph westerly wind" /> |

| Windows Mobile 5, VGA | Windows Mobile 5, QVGA |
|---|---|
| <img src="doc/images/wm5-tee.png" width="210" alt="The opening sand wedge shot at Fern Hollow" /> | <img src="doc/images/wm5-flight.png" width="210" alt="Ball trail and live carry on the overhead map" /> |

The 360LX pictures show 0.14.1. The other screens are from 0.14.0. The Coral Keys demo and stills use the game renderer. The device captures are from [Frond](https://github.com/roge-rm/frond). I brightened the two Jornada captures for this page.

## Build from source

### Palm OS and courses

Install prc-tools-remix, `arm-palmos-gcc` and PilRC. Put the Palm OS SDK 5r3 at `../../palm/palm-os-sdk/sdk-5r3`. You also need Python 3, Pillow and NumPy.

- `make release` builds `build/Par386.prc` and the course files. The debug build currently exceeds the Palm code segment limit.
- `make small compact-courses` builds `build/Par386-small.prc` and the PDBs in `build/compact-courses/`.
- `make host-test` builds and tests the game core with GCC, ASan and UBSan.
- `make courses` compiles the courses into `build/courses/`. Leave out `Par386-Test.pdb` when copying the twelve courses to a device. See the [course format](doc/course-format.md) to make your own.

### Windows builds

Use Wine with Microsoft eMbedded Visual Tools 3.0, the Handheld PC 2000 and Pocket PC SDKs, PilRC and the Python tools above. Set `CE_PREFIX` to your Wine prefix. The compiler and SDK paths under `C:\evc3` are in [tools/ce.mk](tools/ce.mk).

Run `make hpc-sh3`, `make hpc-arm` or `make winmobile-arm`. Each writes the executable and data file to `build/ce/<target>/`. Use the same course PDBs as on Palm OS.

### Packaging

After building both Palm apps, both course sets and all three Windows apps, run `python3 tools/package.py build build/packages` with an empty output folder. It writes five ZIPs, both PRCs and `SHA256SUMS`. Each ZIP includes all twelve courses, installation instructions and the licence.

## Licence

[GPLv3](LICENSE).

The golfer’s swing uses data from the [CMU Motion Capture Database](https://mocap.cs.cmu.edu/), funded by NSF EIA-0196217. See the [golfer asset credits](tools/golfer/ASSETS.md).
