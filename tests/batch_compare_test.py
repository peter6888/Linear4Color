import contextlib
import io
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'scripts'))
import batch_compare_consistency as batch
class Tests(unittest.TestCase):
    def test_selection_and_failures(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);configs=root/'configs';configs.mkdir();probe=root/'probe';probe.write_text('probe')
            for name,text in [('a','10 6'),('b','10 6'),('c','10 6'),('d','20 12'),('bad','invalid')]:
                (configs/(name+'.conf')).write_text(text)
            out=root/'out';args=[str(configs),'--local-probe',str(probe),'--upstream-probe',str(probe),'--output',str(out),'--offset','1','--limit','2']
            detail={'equal':True,'local_states':31,'base_count':16,'final_count':31}
            with patch.object(batch,'compare',side_effect=[detail,subprocess.TimeoutExpired('probe',1)]),contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(batch.main(args),2)
            report=json.loads((out/'batch.json').read_text())
            self.assertEqual(report['selected_files'],['b.conf','c.conf'])
            self.assertEqual(report['counts'],{'equal':1,'timeout':1})
            self.assertEqual((report['discovered'],report['eligible'],report['unsupported']),(5,3,1))
            with contextlib.redirect_stderr(io.StringIO()),self.assertRaises(SystemExit):batch.main(args)
    def test_mismatch_and_probe_error(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);(root/'a.conf').write_text('10 6');probe=root/'probe';probe.write_text('probe')
            args=[str(root),'--local-probe',str(probe),'--upstream-probe',str(probe)]
            for name,value in [('different',{'equal':False,'local_states':31,'base_count':16,'final_count':30}),('probe_error',subprocess.CalledProcessError(1,'probe',stderr='failed'))]:
                with patch.object(batch,'compare',side_effect=value if isinstance(value,Exception) else None,return_value=value),contextlib.redirect_stdout(io.StringIO()):
                    self.assertEqual(batch.main(args+['--output',str(root/name)]),2)
                self.assertEqual(json.loads((root/name/'batch.json').read_text())['counts'],{name:1})
if __name__=='__main__':unittest.main()
