import sys
import tempfile
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import server

class StoreTests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory()
        server.DB=Path(self.tmp.name)/"test.sqlite"
        server.init_db()
        server.last_live=0
    def tearDown(self): self.tmp.cleanup()
    def status(self,cur,cap=3,retained=False):
        server.record(server.PREFIX+"status",{"in":cur,"out":0,"current":cur,"max":cap,
          "status":"OVER_LIMIT" if cur>cap else "MAX" if cur==cap else "AVAILABLE"},retained)
    def test_retained_not_live(self):
        self.status(2,retained=True)
        self.assertEqual(server.last_live,0)
        self.assertEqual(server.state()["snapshot"]["current"],2)
    def test_alert_lifecycle(self):
        self.status(3);self.assertEqual(server.state()["alerts"],[])
        self.status(4);self.status(5);self.status(3)
        a=server.state()["alerts"]
        self.assertEqual(len(a),1);self.assertEqual(a[0]["peak"],5);self.assertIsNotNone(a[0]["ended"])
    def test_inconsistent_event_raw(self):
        server.record(server.PREFIX+"event",{"event":"OUT","in":5,"out":2,"current":4})
        self.assertEqual(server.state()["events"][0]["consistent"],0)
    def test_invalid_status_rejected(self):
        with self.assertRaises(ValueError):
            server.record(server.PREFIX+"status",{"in":1,"out":0,"current":2,"max":3,"status":"AVAILABLE"})
    def test_history_survives_reopen(self):
        self.status(2)
        server.init_db()
        self.assertEqual(server.state()["snapshot"]["current"],2)
    def test_report(self):
        from datetime import date
        server.record(server.PREFIX+"event",{"event":"IN","in":1,"out":0,"current":1})
        r=server.report(date.today().isoformat())
        self.assertEqual(sum(h["incoming"] for h in r["hours"]),1)
        self.assertEqual(len(r["hours"]),24)
    def test_invalid_frame(self):
        with self.assertRaises(ValueError): server.frame(0,100)
if __name__=="__main__": unittest.main()
