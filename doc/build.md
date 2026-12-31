# Build Par 386

[Back to the README](../README.md)

## Palm OS and courses

Install prc-tools-remix, `arm-palmos-gcc` and PilRC. Put the Palm OS SDK 5r3 at `../../palm/palm-os-sdk/sdk-5r3`. You also need Python 3, Pillow and NumPy.

- `make release` builds `build/Par386.prc` and the course files. The debug build currently exceeds the Palm code segment limit.
- `make small compact-courses` builds `build/Par386-small.prc` and the PDBs in `build/compact-courses/`.
- `make host-test` builds and tests the game core with GCC, ASan and UBSan.
- `make courses` compiles the courses into `build/courses/`. Leave out `Par386-Test.pdb` when copying the twelve courses to a device. See the [course format](course-format.md) to make your own.

## Windows builds

Use Wine with Microsoft eMbedded Visual Tools 3.0, the Handheld PC 2000 and Pocket PC SDKs, PilRC and the Python tools above. Set `CE_PREFIX` to your Wine prefix. The compiler and SDK paths under `C:\evc3` are in [tools/ce.mk](../tools/ce.mk).

Run `make hpc-sh3`, `make hpc-arm` or `make winmobile-arm`. Each writes the executable and data file to `build/ce/<target>/`. Use the same course PDBs as on Palm OS.

## Packaging

After building both Palm apps, both course sets and all three Windows apps, run `python3 tools/package.py build build/packages` with an empty output folder. It writes five ZIPs, both PRCs and `SHA256SUMS`. Each ZIP includes all twelve courses, installation instructions and the licence.
