"""Package the five builds. Run python3 tools/package.py BUILD_DIR EMPTY_DIR."""
from argparse import ArgumentParser
from hashlib import sha256
from pathlib import Path
from struct import unpack_from
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

from ce_data import entries


VERSION = "0.14.2"
COURSES = (
    "Fernhollow", "Auldkirk", "Banksiaheath", "Brackenmere", "Carrighead", "Cascadesprings",
    "Coralkeys", "Crocodilebend", "Falesiagrove", "Saffrondunes", "Sakurabay", "Graniteridge",
)
# PE machine and minimum subsystem version
WINDOWS = {
    "hpc-arm": (0x1c0, (2, 11), "Windows CE 2.11 or 3.0, ARM\nHP Jornada 720, 728 and 820"),
    "hpc-sh3": (0x1a2, (2, 0), "Windows CE 2.0, SH3\nHP 360LX"),
    "winmobile-arm": (0x1c0, (4, 20), "Windows Mobile 2003 through 6.5, ARM touchscreen"),
}
CREDIT = """
The data used in this project was obtained from mocap.cs.cmu.edu.
The database was created with funding from NSF EIA-0196217.
"""


def palm_app(path, small):
    data = path.read_bytes()
    resources = dict(entries(path))
    if data[60:68] != b"applP386" or b"code\x00\x01" not in resources:
        raise ValueError(f"Invalid Palm app in {path}")
    if resources.get(b"tver\x00\x01", b"").rstrip(b"\0") != VERSION.encode():
        raise ValueError(f"Expected version {VERSION} in {path}")
    kinds = {key[:4] for key in resources}
    extras = {b"armc", b"Snd8", b"Pic8"}
    if (small and kinds & extras) or (not small and not extras <= kinds):
        raise ValueError(f"Wrong Palm resources in {path}")
    return data


def windows_app(path, machine, version):
    data = path.read_bytes()
    pe, = unpack_from("<I", data, 60)
    if (data[:2] != b"MZ" or unpack_from("<4sH", data, pe) != (b"PE\0\0", machine)
            or unpack_from("<HH", data, pe + 72) != version):
        raise ValueError(f"Wrong Windows target in {path}")
    return data


def courses(folder):
    files = {}
    for name in COURSES:
        path = folder / f"Par386-{name}.pdb"
        data = path.read_bytes()
        if data[60:68] != b"CrseP386":
            raise ValueError(f"Invalid course in {path}")
        files[path.name] = data
    return files


def archive(out, stem, files, install):
    path = out / f"{stem}-{VERSION}.zip"
    files["LICENSE"] = (Path(__file__).resolve().parents[1] / "LICENSE").read_bytes()
    files["INSTALL.txt"] = (install + CREDIT).replace("\n", "\r\n").encode("ascii")
    with ZipFile(path, "x") as z:
        for name, data in files.items():
            # Use a fixed timestamp so rerunning on the same files gives the same ZIP.
            z.writestr(ZipInfo(name), data, compress_type=ZIP_DEFLATED, compresslevel=9)
    with ZipFile(path) as z:
        if z.namelist() != list(files) or any(z.read(k) != v for k, v in files.items()):
            raise ValueError(f"Archive verification failed for {path}")


def package(build, out):
    out.mkdir(parents=True, exist_ok=True)
    if any(out.iterdir()):
        raise SystemExit(f"Output directory must be empty: {out}")
    regular = courses(build / "courses")
    compact = courses(build / "compact-courses")
    for name in regular:
        if len(compact[name]) >= len(regular[name]):
            raise ValueError(f"Expected a smaller compact course for {name}")

    for stem, system, bundle in [
        ("Par386", "Palm OS 3.1 or newer", regular),
        ("Par386-small", "Palm OS 3.0 or newer, 160x160 monochrome or greyscale", compact),
    ]:
        prc = build / f"{stem}.prc"
        app = palm_app(prc, stem == "Par386-small")
        (out / prc.name).write_bytes(app)
        archive(out, stem, {prc.name: app, **bundle}, f"""Par 386 {VERSION} for {system}

Unzip the files on your computer. HotSync {prc.name} and at least
one course PDB to your Palm. Install one app and one copy of each course.

You can also copy course PDBs to /PALM/Programs/Par386/, /PALM/Launcher/
or the root of an SD card. Leave room in handheld memory for a whole course.

Open Par 386 and choose Courses to start a round.
""")

    for target, (machine, version, system) in WINDOWS.items():
        folder = build / "ce" / target
        exe = windows_app(folder / "Par386.exe", machine, version)
        art = (folder / "Par386.dat").read_bytes()
        if not art or art != (build / "ce" / "Par386.dat").read_bytes():
            raise ValueError(f"Wrong game data in {folder}")
        files = {"Par386.exe": exe, "Par386.dat": art, **regular}
        archive(out, f"Par386-{target}", files, f"""Par 386 {VERSION} for {system}

Copy Par386.exe and Par386.dat to a writable folder on your handheld.
Put at least one course PDB beside Par386.exe or in a maps folder
next to it. The game checks maps first.
Open Par386.exe and choose Courses to start a round.

When updating, keep Par386.sav for your round and Par386-*.cfg for
your settings and records.
""")

    sums = [f"{sha256(p.read_bytes()).hexdigest()}  {p.name}\n" for p in sorted(out.iterdir())]
    (out / "SHA256SUMS").write_text("".join(sums), encoding="ascii")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("out", type=Path)
    args = parser.parse_args()
    package(args.build, args.out)
