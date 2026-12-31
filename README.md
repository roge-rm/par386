# Par 386

Par 386 is a golf game for Palm OS, Windows CE and Windows Mobile in the style of early ’90s PC golf games. There are 12 courses. Up to four people can take turns on one handheld.

<p align="center"><img src="doc/images/gameplay.gif" width="320" alt="A 238-yard drive, wedge approach and 20-foot birdie putt on the first hole at Coral Keys" /></p>

[Quick start](#quick-start) · [Devices](#supported-devices) · [Controls](#controls) · [Guides](#guides) · [Screenshots](#screenshots) · [Build](#build-from-source)

## Quick start

1. Download the ZIP for your handheld from [GitHub](https://github.com/roge-rm/par386/releases) or the [PDA catalogue](https://hunke.ws/pda/#par386).
2. [Install the game](doc/install.md) and at least one course PDB.
3. Pick a course under **Courses**. Choose **Play a round**.
4. Choose a game and your players. Tap **Tee off**.

Tap **Map**, then **Menu** to save your round and go back to the clubhouse. Choose **Continue round** to carry on.

## Supported devices

| App | System | Screens |
|---|---|---|
| Regular | Palm OS 3.1 or newer | 1-bit monochrome, 2-bit and 4-bit greyscale, and 8-bit and 16-bit colour |
| Small | Palm OS 3.0 or newer | 160×160 monochrome and greyscale |
| `hpc-sh3` | Windows CE 2.0, HP 360LX | 640×240 greyscale |
| `hpc-arm` | Windows CE 2.11 or 3.0, HP Jornada 720, 728 and 820 | 640×240 and 640×480 colour |
| `winmobile-arm` | Windows Mobile 2003 through 6.5, ARM touchscreen | QVGA and VGA, portrait and landscape |

Tested in [Frond](https://github.com/roge-rm/frond) on the Palm III, IIIx, IIIxe, m125, Tungsten TX, Zire 72, Sony CLIÉ and AlphaSmart Dana. The Windows tests covered the HP models above, Pocket PC 2003 SE and Windows Mobile 5 and 6.5. Hardware checks are still due.

## Controls

| To | Tap |
|---|---|
| Aim | The view or a spot on the map |
| Change clubs | The club |
| Swing | **Swing**, then tap for power and again as the marker comes back to the snap line |
| Putt | **Putt**, then tap for power |

## Guides

| Guide | What's in it |
|---|---|
| [Installation](doc/install.md) | Palm OS, SD cards and Windows course folders |
| [Courses](doc/playing.md#courses) | Par and yardage for all 12 courses |
| [Games and practice](doc/playing.md#games-and-practice) | Scoring, computer players, tournaments and practice |
| [Controls](doc/playing.md#controls) | Palm buttons, Jog Dial, pen and keyboard |
| [Display and sound](doc/playing.md#display-and-sound) | Shot views, wide screens and sound settings |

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
| <img src="doc/images/360lx-snap.png" width="640" alt="The marker returning to the snap line at 41% power" /> |

| Putting practice |
|---|
| <img src="doc/images/360lx-green.png" width="640" alt="Controls on the left with the pace mark for a 33-foot putt" /> |

| HP Jornada 720 |
|---|
| <img src="doc/images/720-tee.png" width="640" alt="First tee at Granite Ridge with the map to the left and driver selected" /> |

| HP Jornada 820 |
|---|
| <img src="doc/images/820-tee.png" width="640" alt="The first tee at Coral Keys with a 30 mph westerly wind" /> |

| Windows Mobile 5, VGA | Windows Mobile 5, QVGA |
|---|---|
| <img src="doc/images/wm5-tee.png" width="210" alt="The opening sand wedge shot at Fern Hollow" /> | <img src="doc/images/wm5-flight.png" width="210" alt="Ball trail and live carry on the overhead map" /> |

The 360LX pictures show 0.14.2. The other screens are from 0.14.0. The Coral Keys demo and stills use the game renderer. The device screenshots are from Frond. I brightened the two Jornada captures for this page.

## Build from source

See [Build Par 386](doc/build.md) for the tools and build commands. You can also [make your own courses](doc/course-format.md).

## Licence

[GPLv3](LICENSE).

The golfer’s swing uses data from the [CMU Motion Capture Database](https://mocap.cs.cmu.edu/), funded by NSF EIA-0196217. <br>See the [golfer asset credits](tools/golfer/ASSETS.md).
