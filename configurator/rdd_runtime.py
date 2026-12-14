"""Standalone RDD profile storage and session handling (game files only)."""
from pathlib import Path
from datetime import datetime
import configparser
import hashlib
import json
import math
import os
import re
import shutil
import subprocess
import tempfile

MODES = ('Original', 'Easy', 'Normal', 'Hard', 'Nightmare', 'Impossible')
PATCH = 'AttribMods/RDD_V247_Balance.nfsms'
STATE = 'scripts/RDD_PoliceProfile.json'
INI = 'scripts/RDD_Police_v10.ini'
MAIN = 'scripts/ReduxDynamicDifficulty.ini'
LOG = 'scripts/ReduxDynamicDifficulty.log'


def read_json(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def digest(data):
    return hashlib.sha256(data).hexdigest()


def atomic_write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    temp = None
    try:
        with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as f:
            temp = Path(f.name)
            f.write(data)
        os.replace(temp, path)
    finally:
        if temp is not None:
            temp.unlink(missing_ok=True)


def snapshot(paths):
    return {p: p.read_bytes() if p.exists() else None for p in paths}


def restore(saved):
    for path, data in saved.items():
        if data is None:
            path.unlink(missing_ok=True)
        else:
            atomic_write(path, data)


def running():
    if os.name != 'nt':
        return False
    result = subprocess.run(['tasklist', '/FI', 'IMAGENAME eq speed.exe', '/FO', 'CSV', '/NH'],
                            capture_output=True, text=True, check=True,
                            creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
    return '"speed.exe"' in result.stdout.lower()


def config(game):
    c = configparser.ConfigParser(interpolation=None)
    c.read_string((game / MAIN).read_text(encoding='utf-8-sig'))
    return c


class Runtime:
    def __init__(self, folder, backup_root):
        self.folder = Path(folder)
        self.backup_root = Path(backup_root)
        self.catalog = read_json(self.folder / 'catalog.json')
        self.manifest = read_json(self.folder / 'manifest.json')
        if self.catalog['version'] != 248 or self.manifest['balance_version'] != 248 or self.manifest['version'] != 256:
            raise ValueError('Unsupported RDD profile catalog')
        for obj in (self.catalog, self.manifest):
            if set(obj['profiles']) != set(MODES[1:]):
                raise ValueError('Invalid profile modes')
            if any(set(v) != {str(r) for r in range(1,16)} for v in obj['profiles'].values()):
                raise ValueError('Invalid profile ranks')

    def data(self, mode, rank):
        if mode not in MODES or type(rank) is not int or not 1 <= rank <= 15:
            raise ValueError('Invalid difficulty or rank')
        if mode == 'Original':
            return None, 0
        entry = self.manifest['profiles'][mode][str(rank)]
        rel = f'{mode}/rank_{rank:02d}.nfsms'
        intensity = self.catalog['profiles'][mode][str(rank)]
        if entry['file'] != rel or entry['intensity'] != intensity or not math.isfinite(intensity) or not 0 < intensity <= 1:
            raise ValueError('Invalid profile metadata')
        raw = (self.folder / rel).read_bytes()
        if digest(raw) != entry['sha256']:
            raise ValueError(f'Profile checksum mismatch: {rel}')
        lines = [line for line in raw.decode('ascii').splitlines() if line.strip()]
        if len(lines) != entry['commands'] or not lines or any(not line.startswith('update_field ') for line in lines):
            raise ValueError(f'Invalid profile contents: {rel}')
        return raw, intensity

    def state(self, game):
        game = Path(game)
        patch = game / PATCH
        raw = patch.read_bytes() if patch.exists() else None
        stored = game / STATE
        if stored.exists():
            s = read_json(stored)
            expected, intensity = self.data(s['mode'], s['blacklist_rank'])
            if raw != expected or s['intensity'] != intensity:
                raise ValueError('Saved profile and installed patch disagree. Restore the matching patch/state before continuing.')
            return s
        # One-time migration: accept the legacy mode/rank only when the actual patch matches.
        legacy = self.folder / 'active.json'
        if legacy.exists():
            s = read_json(legacy)
            expected, intensity = self.data(s['mode'], s['blacklist_rank'])
            if raw == expected and s['intensity'] == intensity:
                return s
        if raw is None:
            return {'mode':'Original', 'blacklist_rank':15, 'intensity':0}
        matches = [(m,int(r)) for m, rows in self.manifest['profiles'].items()
                   for r,e in rows.items() if e['sha256'] == digest(raw)]
        if len(matches) == 1:
            m,r = matches[0]
            _, i = self.data(m,r)
            return {'mode':m,'blacklist_rank':r,'intensity':i}
        raise ValueError('Existing RDD patch is unknown or ambiguous. Copy the matching legacy active.json into profiles/police for migration.')

    def apply(self, game, mode, rank):
        game = Path(game)
        if running():
            raise RuntimeError('Close speed.exe before saving.')
        raw, intensity = self.data(mode, rank)
        self.state(game)  # Never silently overwrite an unrecognized existing patch.
        c = config(game)
        if mode != 'Original':
            if not (game / 'NFSAttribLoader_MostWanted.asi').is_file():
                raise RuntimeError('AttribLoader is required for native profiles.')
            if c.get('General','Enabled',fallback='0') != '1' or c.get('General','PreviewOnly',fallback='1') != '0':
                raise RuntimeError('Police patch requires RDD enabled and preview disabled.')
        ini = game / INI
        patch = game / PATCH
        state = game / STATE
        old = snapshot([ini, patch, state])
        data = old[ini]
        if data is None:
            raise FileNotFoundError(ini)
        for key in ('EnablePerformance','EnableFleet'):
            data, count = re.subn(rb'^([ \t]*'+key.encode('ascii')+rb'[ \t]*=[ \t]*)[01]\b',
                                 lambda m:m.group(1)+b'0', data, flags=re.MULTILINE|re.IGNORECASE)
            if count != 1:
                raise ValueError(f'Unexpected configuration: {key}')
        result = {'manager_version':257,'balance_version':248,'mode':mode,'blacklist_rank':rank,
                  'intensity':intensity,'restart_required':True,
                  'allowed_profile':c.get('General','AllowedProfile',fallback='')}
        backup = self.backup_root / ('V257-'+datetime.now().strftime('%Y%m%d-%H%M%S-%f'))
        backup.mkdir(parents=True)
        for path, content in old.items():
            if content is not None:
                (backup / path.name).write_bytes(content)
        if running():
            raise RuntimeError('Close speed.exe before saving.')
        try:
            atomic_write(ini,data)
            if raw is None:
                patch.unlink(missing_ok=True)
            else:
                atomic_write(patch,raw)
            atomic_write(state,json.dumps(result,indent=2).encode('utf-8'))
        except Exception:
            restore(old)
            raise
        return result

    def begin(self, game):
        game = Path(game)
        if running():
            raise RuntimeError('Close speed.exe first.')
        state = self.state(game)
        if not (game / STATE).is_file():
            raise RuntimeError('Save the profile before launching.')
        c = config(game)
        if state['mode'] != 'Original' and (c.get('General','Enabled',fallback='0') != '1' or c.get('General','PreviewOnly',fallback='1') != '0'):
            raise RuntimeError('Police patch requires RDD enabled and preview disabled.')
        if state.get('allowed_profile') != c.get('General','AllowedProfile',fallback=''):
            raise RuntimeError('Saved profile name changed; save configuration again.')
        log = game / LOG
        if log.exists():
            archive = self.backup_root / 'V257-SessionLogs'
            archive.mkdir(parents=True,exist_ok=True)
            shutil.copy2(log,archive/(datetime.now().strftime('%Y%m%d-%H%M%S-%f')+'.log'))
            log.unlink()
        return {'game':game,'state':state,'files':snapshot([game/STATE,game/MAIN,game/PATCH,game/INI])}

    def finish(self, session, code):
        game = session['game']
        state = session['state']
        if code != 0 or running():
            raise RuntimeError('Abnormal game exit or game still running; profile preserved.')
        if snapshot(session['files']) != session['files']:
            raise RuntimeError('Configuration changed during session; profile preserved.')
        if state['mode'] == 'Original':
            return state
        log = game / LOG
        if not log.is_file():
            raise RuntimeError('No fresh session log; profile preserved.')
        rank = detect_rank(log.read_text(encoding='utf-8-sig',errors='replace'))
        if rank is None or rank > state['blacklist_rank']:
            raise RuntimeError('No authorized rank or unexpected regression; profile preserved.')
        if rank != state['blacklist_rank']:
            return self.apply(game,state['mode'],rank)
        return state


def detect_rank(text):
    lines = [line for line in text.splitlines() if line.startswith('PERFORMANCE ')]
    if not lines:
        return None
    fields = dict(re.findall(r'\b(\w+)=([^\s]+)',lines[-1]))
    if fields.get('profileAuthorized') != '1' or fields.get('profileLoaded') != '1':
        return None
    rank = fields.get('rank','')
    return int(rank) if rank.isdigit() and 1 <= int(rank) <= 15 else None
