from pathlib import Path
import tempfile
import json
import shutil
import unittest
from unittest.mock import patch
import rdd_runtime as rr

HERE = Path(__file__).resolve().parent

class RuntimeTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.base = Path(self.temp.name)
        self.profiles = self.base / 'profiles'
        shutil.copytree(HERE/'profiles/police', self.profiles, ignore=shutil.ignore_patterns('active.json'))
        self.rt = rr.Runtime(self.profiles, self.base/'backups')
        self.game = self.base/'different install path'
        for folder in ('scripts','AttribMods'):
            (self.game/folder).mkdir(parents=True,exist_ok=True)
        (self.game/'speed.exe').write_bytes(b'dummy test file')
        (self.game/'NFSAttribLoader_MostWanted.asi').write_bytes(b'dummy test file')
        (self.game/rr.MAIN).write_text('[General]\nEnabled=1\nPreviewOnly=0\nAllowedProfile=ReduxTest\n')
        (self.game/rr.INI).write_bytes(b'[Police]\nEnablePerformance=1\nEnableFleet=1\n')
        self.mock = patch.object(rr,'running',return_value=False)
        self.mock.start()
        self.addCleanup(self.mock.stop)
        self.addCleanup(self.temp.cleanup)

    def test_all_75(self):
        for mode in rr.MODES[1:]:
            for rank in range(1,16):
                raw,i = self.rt.data(mode,rank)
                self.assertTrue(raw and 0<i<=1)
        raw,i = self.rt.data('Nightmare',9)
        self.assertEqual(i,.68)
        self.assertEqual(rr.digest(raw),'1775bab4b72a9937ef0bb8fc304bf87a204655f9474fe56ec17ae1c7f62e4ebe')

    def test_apply_and_original(self):
        self.assertEqual(self.rt.state(self.game)['mode'],'Original')
        s=self.rt.apply(self.game,'Nightmare',9)
        self.assertEqual(self.rt.state(self.game),s)
        self.assertEqual((self.game/rr.PATCH).read_bytes(),self.rt.data('Nightmare',9)[0])
        self.assertIn(b'EnablePerformance=0',(self.game/rr.INI).read_bytes())
        self.rt.apply(self.game,'Easy',15)
        self.assertEqual(self.rt.state(self.game)['mode'],'Easy')
        self.rt.apply(self.game,'Original',15)
        self.assertFalse((self.game/rr.PATCH).exists())
        self.assertEqual(self.rt.state(self.game)['mode'],'Original')

    def test_ambiguous_migration(self):
        raw,i=self.rt.data('Nightmare',9)
        (self.game/rr.PATCH).write_bytes(raw)
        with self.assertRaisesRegex(ValueError,'ambiguous'):
            self.rt.state(self.game)
        (self.profiles/'active.json').write_text(json.dumps({'mode':'Nightmare','blacklist_rank':9,'intensity':i}))
        self.assertEqual(self.rt.state(self.game)['mode'],'Nightmare')
        self.rt.apply(self.game,'Nightmare',9)
        self.assertTrue((self.game/rr.STATE).exists())

    def test_bad_hash(self):
        (self.profiles/'Nightmare/rank_09.nfsms').write_text('corrupt')
        with self.assertRaisesRegex(ValueError,'checksum'):
            self.rt.apply(self.game,'Nightmare',9)
        self.assertFalse((self.game/rr.PATCH).exists())

    def test_unknown_patch(self):
        (self.game/rr.PATCH).write_bytes(b'not recognized')
        with self.assertRaises(ValueError):
            self.rt.apply(self.game,'Nightmare',9)
        self.assertEqual((self.game/rr.PATCH).read_bytes(),b'not recognized')

    def test_rollback(self):
        self.rt.apply(self.game,'Nightmare',9)
        old=rr.snapshot([self.game/rr.PATCH,self.game/rr.INI,self.game/rr.STATE])
        original=rr.atomic_write
        fail=[True]
        def writer(path,data):
            if path == self.game/rr.STATE and fail[0]:
                fail[0]=False
                raise OSError('simulated write failure')
            original(path,data)
        with patch.object(rr,'atomic_write',side_effect=writer):
            with self.assertRaises(OSError):
                self.rt.apply(self.game,'Easy',15)
        self.assertEqual(rr.snapshot(old),old)

    def test_progression(self):
        self.rt.apply(self.game,'Nightmare',9)
        (self.game/rr.LOG).write_text('PERFORMANCE profileAuthorized=1 profileLoaded=1 rank=1\n')
        session=self.rt.begin(self.game)
        self.assertFalse((self.game/rr.LOG).exists())
        (self.game/rr.LOG).write_text('PERFORMANCE profileAuthorized=1 profileLoaded=1 rank=8\n')
        s=self.rt.finish(session,0)
        self.assertEqual(s['blacklist_rank'],8)
        self.assertEqual(s['intensity'],.706667)

    def test_reject_unauthorized(self):
        self.rt.apply(self.game,'Nightmare',9)
        session=self.rt.begin(self.game)
        (self.game/rr.LOG).write_text('PERFORMANCE profileAuthorized=1 profileLoaded=1 rank=8\nPERFORMANCE profileAuthorized=0 profileLoaded=1 rank=8\n')
        with self.assertRaises(RuntimeError): self.rt.finish(session,0)
        self.assertEqual(self.rt.state(self.game)['blacklist_rank'],9)

    def test_changed_configuration(self):
        self.rt.apply(self.game,'Nightmare',9)
        session=self.rt.begin(self.game)
        (self.game/rr.MAIN).write_text('[General]\nEnabled=1\nPreviewOnly=0\nAllowedProfile=Other\n')
        with self.assertRaises(RuntimeError): self.rt.finish(session,0)
        self.assertEqual(self.rt.state(self.game)['blacklist_rank'],9)

    def test_abnormal_exit(self):
        self.rt.apply(self.game,'Nightmare',9)
        session=self.rt.begin(self.game)
        with self.assertRaises(RuntimeError): self.rt.finish(session,1)
        self.assertEqual(self.rt.state(self.game)['blacklist_rank'],9)

if __name__=='__main__': unittest.main(verbosity=2)
