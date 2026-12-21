import unittest, time
from REMOTE import Relay, BLOCKS
class TestRelay(unittest.TestCase):
 def setUp(self):
  self.r=Relay(); self.s={'armed':True,'slot':52,'revision':'r1','chain':['FX1','FX2','AMP','CAB','DEL','MOD','REV','EQ'],'blocks':dict.fromkeys(BLOCKS,False),'details':{n:{'title':n,'variant':0,'params':[{'label':'Test','display':'50%','editable':n!='DEL','t':.5}]} for n in BLOCKS}}
  self.r.call('desktop','/api/publish',{'state':self.s})
 def cmd(self,a,rev='r1'):return self.r.call('phone','/api/command',{'revision':rev,'action':a})
 def test_valid(self):
  for a in [{'kind':'toggle','name':n,'on':True} for n in BLOCKS]+[{'kind':'param','name':'EQ','index':0,'t':.6,'variant':0,'count':1},{'kind':'chain','name':'FX1','delta':1},{'kind':'recall','slot':53}]:
   self.r.call('desktop','/api/publish',{'state':self.s});self.cmd(a); c=self.r.call('desktop','/api/take',{})['command'];self.assertEqual(c['action'],a);self.assertIsNone(self.r.call('desktop','/api/take',{})['command']);self.r.call('desktop','/api/result',{'id':c['id'],'result':'test'}); self.assertIsNone(self.r.call('phone','/api/state',{})['state'])
 def test_invalid(self):
  for a in [{'kind':'toggle','name':'SYNTH','on':True},{'kind':'toggle','name':'FX1','on':1},{'kind':'chain','name':'FX1','delta':-1},{'kind':'chain','name':'EQ','delta':1},{'kind':'recall','slot':64},{'kind':'recall','slot':True},{'kind':'param','name':'EQ','index':0,'t':float('nan'),'variant':0,'count':1},{'kind':'param','name':'DEL','index':0,'t':.6,'variant':0,'count':1},{'kind':'param','name':'EQ','index':0,'t':.6,'variant':1,'count':1},{'kind':'save'},{'kind':'midi','bytes':[240]}]:
   with self.assertRaises(ValueError):self.cmd(a)
 def test_stale_disarm(self):
  a={'kind':'toggle','name':'FX1','on':True}
  with self.assertRaises(ValueError):self.cmd(a,'stale')
  self.cmd(a)
  with self.assertRaises(ValueError):self.cmd(a)
  self.s['armed']=False;self.r.call('desktop','/api/publish',{'state':self.s});self.assertIsNone(self.r.call('desktop','/api/take',{})['command'])
  with self.assertRaises(ValueError):self.cmd(a)
 def test_expiry(self):
  self.cmd({'kind':'recall','slot':1});self.r.pending['deadline']=time.monotonic()-1;self.assertIsNone(self.r.call('desktop','/api/take',{})['command'])
  self.r.at=time.monotonic()-6;self.assertIsNone(self.r.call('phone','/api/state',{})['state'])
 def test_roles(self):
  for role,path in [('phone','/api/take'),('phone','/api/publish'),('phone','/api/result'),('desktop','/api/command')]:
   with self.assertRaises(ValueError):self.r.call(role,path,{})
if __name__=='__main__':unittest.main(verbosity=2)
