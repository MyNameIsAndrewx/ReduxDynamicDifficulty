import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import tkinter as tk

from pathlib import Path
from tkinter import filedialog, messagebox

VERSION = "1.0.1 Beta Lite"
GENERATED = ["AttribMods/RDD_V247_Balance.nfsms", "scripts/RDD_PoliceProfile.json"]
LEGACY_PATCH = "AttribMods/RDD_PoliceCompatibility.nfsms"

SUPPORTED_HASH = (
    "9B2ADB097A34350078629E2471A375B1A"
    "09B0942BFB15EEAD7CBEE5E47B8142E"
)

BASE = Path(getattr(
    sys, "_MEIPASS",
    Path(__file__).resolve().parent
))

PAYLOAD = BASE / "payload"

FILES = sorted(p.relative_to(PAYLOAD).as_posix() for p in PAYLOAD.rglob("*") if p.is_file() and "__pycache__" not in p.parts)


def sha256(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(1048576), b""):
            h.update(block)
    return h.hexdigest().upper()

def running():

    result = subprocess.run(
        ["tasklist", "/FO", "CSV", "/NH"],
        capture_output=True,
        text=True,
        errors="replace",
        check=True,
        creationflags=getattr(
            subprocess, "CREATE_NO_WINDOW", 0
        )
    )

    output = result.stdout.lower()

    return (
        '"speed.exe"' in output
        or '"rdd_configurator.exe"' in output


    )

def check_closed():
    if running():
        raise RuntimeError(
            "Close the game and RDD Configurator first."
        )

def validate_game(game):

    executable = game / "speed.exe"

    if not executable.is_file():
        raise RuntimeError("speed.exe not found.")

    if sha256(executable) != SUPPORTED_HASH:
        raise RuntimeError(
            "Unsupported speed.exe version. "
            "Installation cancelled."
        )

    if not (game / "scripts").is_dir():
        raise RuntimeError(
            "Scripts folder not found."
        )

def validate_paths(game, files=None):

    for rel in (FILES if files is None else files) + [".rdd-install"]:

        path = game

        for part in Path(rel).parts:
            path = path / part

            if (
                path.is_symlink()
                or getattr(path, "is_junction", lambda: False)()
            ):
                raise RuntimeError(
                    "Linked path not supported: " + str(path)
                )

def atomic_copy(source, destination):

    destination.parent.mkdir(
        parents=True, exist_ok=True
    )

    fd, name = tempfile.mkstemp(
        dir=destination.parent
    )

    os.close(fd)
    temporary = Path(name)

    try:
        shutil.copy2(source, temporary)
        os.replace(temporary, destination)
    finally:
        temporary.unlink(missing_ok=True)

def write_manifest(path, data):

    temp = path.with_suffix(".tmp")

    temp.write_text(
        json.dumps(data, indent=2),
        encoding="utf-8"
    )

    os.replace(temp, path)

def install(game):

    check_closed()
    validate_game(game)

    files = FILES + GENERATED
    validate_paths(game, files + [LEGACY_PATCH])
    if any((game / rel).exists() for rel in GENERATED + [LEGACY_PATCH]):
        raise RuntimeError("Existing RDD police files detected. Use a clean test installation or uninstall the previous version first.")
    if not (game / "NFSAttribLoader_MostWanted.asi").is_file():
        raise RuntimeError("Missing NFSAttribLoader_MostWanted.asi")
    if sha256(game / "NFSAttribLoader_MostWanted.asi") != "7D948B6D4F464BAD97B3C3C38AB6A4B5298AEDBE291AD19D99F1099D868F9A4F":
        raise RuntimeError("Unsupported AttribLoader version")
    if not {
        "RDD_Runtime/RDD_Configurator_v257.py",
        "RDD_Runtime/rdd_runtime.py",
        "RDD_Runtime/profiles/police/catalog.json",
        "RDD_Runtime/profiles/police/manifest.json",
        "scripts/ReduxDynamicDifficulty.asi"
    }.issubset(FILES):
        raise RuntimeError("Incomplete payload")

    state = game / ".rdd-install"
    manifest = state / "manifest.json"

    if state.exists():
        raise RuntimeError(
            "An existing RDD installation was detected. "
            "Uninstall it before reinstalling."
        )

    for rel in FILES:
        if not (PAYLOAD / rel).is_file():
            raise RuntimeError(
                "Missing installation file: " + rel
            )

    state.mkdir()

    originals = state / "originals"
    originals.mkdir()

    records = []
    changed = []

    try:

        # Back up all existing files before writing.

        for rel in files:

            destination = game / rel
            existed = destination.exists()

            if existed:
                backup = originals / rel
                backup.parent.mkdir(
                    parents=True, exist_ok=True
                )

                shutil.copy2(destination, backup)

                if sha256(backup) != sha256(destination):
                    raise RuntimeError(
                        "Backup verification failed: " + rel
                    )

            records.append({
                "path": rel,
                "existed": existed,
                "preserved": (
                    False
                )
            })

        write_manifest(manifest, {
            "version": VERSION,
            "status": "installing",
            "files": records
        })

        check_closed()

        for entry in records:

            if entry["preserved"]:
                continue

            rel = entry["path"]
            destination = game / rel

            if rel in GENERATED:
                continue
            atomic_copy(PAYLOAD / rel, destination)
            expected = sha256(PAYLOAD / rel)

            changed.append(entry)

            if sha256(destination) != expected:
                raise RuntimeError(
                    "Installation verification failed: " + rel
                )

        write_manifest(manifest, {
            "version": VERSION,
            "status": "installed",
            "files": records
        })

    except Exception:

        for entry in reversed(changed):

            rel = entry["path"]
            destination = game / rel

            if entry["existed"]:
                atomic_copy(originals / rel, destination)
            else:
                destination.unlink(missing_ok=True)

        shutil.rmtree(state)
        raise

def uninstall(game):

    check_closed()
    validate_paths(game)

    state = game / ".rdd-install"
    manifest = state / "manifest.json"

    if not manifest.is_file():
        raise RuntimeError(
            "No installation record found."
        )

    data = json.loads(
        manifest.read_text(encoding="utf-8")
    )

    if data.get("status") != "installed":
        raise RuntimeError(
            "Incomplete installation. "
            "Manual recovery required."
        )

    records = data["files"]

    paths = sorted(e["path"] for e in records)

    allowed = [sorted(FILES + GENERATED)]

    if data.get("version") != VERSION:
        raise RuntimeError(
            "Use the matching previous installer."
        )

    if paths not in allowed:
        raise RuntimeError(
            "Invalid installation record."
        )

    validate_paths(game, paths)

    # Verify recovery files before making changes.

    for entry in records:

        if entry["existed"] and not entry["preserved"]:
            if not (
                state / "originals" / entry["path"]
            ).is_file():
                raise RuntimeError("Missing original backup.")

    # Archive current files before uninstalling.

    archive = Path(tempfile.mkdtemp(
        prefix="RDD_Uninstalled_",
        dir=game
    ))

    for entry in records:

        rel = entry["path"]
        source = game / rel

        if source.is_file():
            destination = archive / rel
            destination.parent.mkdir(
                parents=True, exist_ok=True
            )

            shutil.copy2(source, destination)

    check_closed()

    changed = []

    try:

        for entry in records:

            if entry["preserved"]:
                continue

            rel = entry["path"]
            destination = game / rel

            if entry["existed"]:
                atomic_copy(
                    state / "originals" / rel,
                    destination
                )
            else:
                destination.unlink(missing_ok=True)

            changed.append(entry)

    except Exception:

        for entry in reversed(changed):

            rel = entry["path"]

            if (archive / rel).is_file():
                atomic_copy(archive / rel, game / rel)
            else:
                (game / rel).unlink(missing_ok=True)

        raise

    shutil.rmtree(state)

    # RC2: Remove empty runtime directories only.
    runtime = game / "RDD_Runtime"

    if runtime.is_dir() and not runtime.is_symlink():
        directories = sorted(
            (
                p for p in runtime.rglob("*")
                if p.is_dir() and not p.is_symlink()
            ),
            key=lambda p: len(p.parts),
            reverse=True
        )

        for directory in directories + [runtime]:
            try:
                directory.rmdir()
            except OSError:
                pass

    return archive


class Installer:

    def __init__(self):

        self.root = tk.Tk()

        self.root.title(
            "Redux Dynamic Difficulty Setup"
        )

        self.root.geometry("720x480")
        self.root.resizable(False, False)
        self.root.configure(bg="#10141a")

        self.path = tk.StringVar()
        self.status = tk.StringVar(value="Ready")

        tk.Label(
            self.root,
            text="REDUX / DYNAMIC DIFFICULTY",
            bg="#10141a",
            fg="#f2b84b",
            font=("Segoe UI", 21, "bold")
        ).pack(pady=(25, 5))

        tk.Label(
            self.root,
            text="Installation Manager | " + VERSION,
            bg="#10141a",
            fg="#9eabb8",
            font=("Segoe UI", 11)
        ).pack()

        panel = tk.Frame(
            self.root,
            bg="#1d2530",
            padx=20,
            pady=20
        )

        panel.pack(
            fill="x", padx=25, pady=25
        )

        tk.Label(
            panel,
            text="Select your game folder",
            bg="#1d2530",
            fg="white",
            font=("Segoe UI", 11, "bold")
        ).pack(anchor="w")

        row = tk.Frame(panel, bg="#1d2530")
        row.pack(fill="x", pady=12)

        tk.Entry(
            row,
            textvariable=self.path,
            bg="#121821",
            fg="white",
            insertbackground="white",
            font=("Segoe UI", 10)
        ).pack(
            side="left", fill="x",
            expand=True, ipady=8
        )

        tk.Button(
            row,
            text="Browse...",
            command=self.browse
        ).pack(side="right", padx=(10, 0))

        tk.Label(panel, text="Requires compatible Redux and AttribLoader.",
                 bg="#1d2530", fg="#9eabb8").pack(anchor="w")

        buttons = tk.Frame(panel, bg="#1d2530")
        buttons.pack(fill="x", pady=10)

        tk.Button(
            buttons,
            text="Install",
            command=self.do_install,
            bg="#f2b84b",
            fg="#10141a",
            font=("Segoe UI", 11, "bold"),
            width=21,
            pady=9
        ).pack(side="left", padx=(0, 12))

        tk.Button(
            buttons,
            text="Uninstall",
            command=self.do_uninstall,
            bg="#252f3b",
            fg="white",
            font=("Segoe UI", 11),
            width=21,
            pady=9
        ).pack(side="left")

        tk.Label(
            self.root,
            textvariable=self.status,
            bg="#10141a",
            fg="#9eabb8",
            wraplength=660
        ).pack()

    def browse(self):

        folder = filedialog.askdirectory()

        if folder:
            self.path.set(folder)

    def game_folder(self):

        value = self.path.get().strip()

        if not value:
            raise RuntimeError(
                "Select the game folder first."
            )

        return Path(value).resolve(strict=True)

    def do_install(self):

        try:
            game = self.game_folder()

            if not messagebox.askyesno(
                "Install RDD",
                "Install RDD into the selected folder?\n"
                "Existing managed files will be backed up and replaced."
            ):
                return

            install(game)

            self.status.set(
                "Installation successful."
            )

            messagebox.showinfo(
                "Installation complete",
                "RDD installed successfully.\n\n"
                "Close the installer and open Launch-RDD.bat. Select the "
                "game folder and configure your profile."
            )

        except Exception as e:
            self.status.set("Installation failed.")
            messagebox.showerror("Error", str(e))

    def do_uninstall(self):

        try:
            game = self.game_folder()

            if not messagebox.askyesno(
                "Uninstall RDD",
                "Restore the files that existed before "
                "this installation?"
            ):
                return

            archive = uninstall(game)

            self.status.set(
                "Uninstallation successful."
            )

            messagebox.showinfo(
                "Uninstallation complete",
                "Files archived at:\n" + str(archive)
            )

        except Exception as e:
            self.status.set("Uninstallation failed.")
            messagebox.showerror("Error", str(e))


if __name__ == "__main__":
    Installer().root.mainloop()




