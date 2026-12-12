"""Live world generation checks, including NewGame outside the vector boundary.

Each case starts the C++ implementation (worldgen_compare.exe, built from
worldgen_compare.cpp) and the original routine (NewGame, RandYard or RandWorld, executed
under Unicorn by simant_recon's tools/behavior.py from the locked SIMANT.EXE) from the same
state, and compares all bindings afterwards, both random generator states included. The
implementation receives only the initial state, the seeds, the scenario and the decoded
sine resource; nothing computed by the original is fed to it.

    g++ -std=c++20 -O1 -Icore/include tests/oracle/worldgen_compare.cpp core/src/*.cpp \
        -o build/oracle/worldgen_compare.exe
    copy this file next to the executable and run it there:
    python worldgen_compare.py TYPE,SEED,BLACK,RED,PATCH_X,PATCH_Y ...

SEED -2 runs NewGame(TYPE), SEED -1 runs RandYard, any other value RandWorld.
simant_recon is expected at D:/Prog/simant_recon with its assets and a current semantic
export. Verified 2026-12-11 at simant_recon 9d704528: 61 cases, no difference.
"""
import json,re,pathlib
r=pathlib.Path('D:/Prog/simant_recon')
e=r/'build/current/semantic/export'
s=r/'src/simulation'
m=r/'evidence/semantic'
def read(p):return json.loads(p.read_bytes())
g={a['name']:a for a in read(e/'globals.json')['globals']}
import sys,struct,types
sys.dont_write_bytecode=True
sys.path.insert(0,str(r/'tools'))
import behavior as b
import formats
def machine(n):
 return b.Machine(types.SimpleNamespace(function=b.functions.get(n),vectors={b.exe.MANAGER_SEG * 16 + x.offset: x for x in b.exe.load().vectors}))
import subprocess,collections
sine=next(struct.unpack('>64h',a.payload) for a in formats.database((r/'assets/SHARED.NDX').read_bytes(),(r/'assets/SHARED.DAT').read_bytes()) if a.kind==9 and a.id==1000)
# File-local byte arrays are outside globals.json. Follow oracle/vector_layout.py:
# require complete _DATA coverage in declaration order, with MSC word alignment.
private = {}
for module in b.modules.load_manifest()["modules"].values():
 path = module["source"]
 if path not in ("src/simulation/map_patches.c", "src/simulation/yard_creatures.c"):
  continue
 slot = module["placements"]["_DATA"]
 base = slot["seg"] * 16 + slot["off"]
 source = (r / path).read_text(encoding="latin1")
 pos = 0
 for name, dims in re.findall(r"^static unsigned char (\w+)((?:\[\d+\])+)", source, re.M):
  size = 1
  for dim in re.findall(r"\d+", dims):
   size *= int(dim)
  pos += pos % 2
  key = path + "::" + name
  private[key] = base + pos
  g[key] = {"size_bytes": {"bytes": size}}
  pos += size
 assert pos == slot["size"], path

def address(n):
 if n in private:return private[n]
 if n=='runtime_lcg':return b.match.DGROUP_SEG*16+0x7bbe
 if n=='sine_quadrant_resource':return 0x90000
 return b.symbol_address(n)
def decode(lines):
 out={}
 for line in lines.splitlines():
  if not line:continue
  name,t,*values=line.split()
  out[name]=struct.pack('<'+str(len(values))+'bBhHiI'[int(t)],*map(int,values))
  if name not in ('runtime_lcg','sine_quadrant_resource'):assert len(out[name])==g[name]['size_bytes']['bytes'],name
 return out
class Observer(b.Machine):
 def _on_block(self,cpu,address,size,userdata):
  if address in self.callback_addresses:
   n,cb=self.callback_addresses[address]
   unit=b.symbol(n).get('unit','root')
   if address==b.symbol_address(n) and unit!='root' and unit not in self.loaded_units:
    removed=self.callback_addresses.pop(address)
    try:return super()._on_block(cpu,address,size,userdata)
    finally:self.callback_addresses[address]=removed
   self.effects[n]+=1
   if n=='DoScenario':self.set_reg('ax',0x200+[6,2,3,4][self.game_type])
   if n in ('win_IsWinOpen','win_is_zoomed'):self.set_reg('ax',1)
   if n=='edit_load_terrain_tiles':
    self.set_word(b.symbol_address('TERRAINset'),self.word(self.reg('ss')*16+self.reg('sp')+4))
   self._return_far(cb.pop)
   return
  super()._on_block(cpu,address,size,userdata)
def compare(*args):
 data=' '.join(map(str,(*sine,*args)))
 pre,expected,_=subprocess.check_output([pathlib.Path(__file__).with_suffix('.exe')],text=True,input=data).split('-\n')
 pre,expected=decode(pre),decode(expected)
 fn='NewGame' if args[1]==-2 else 'RandYard' if args[1]<0 else 'RandWorld'
 vm=Observer(types.SimpleNamespace(function=b.functions.get(fn),vectors={b.exe.MANAGER_SEG * 16 + x.offset: x for x in b.exe.load().vectors}))
 vm.effects=collections.Counter()
 entries=[(address(n),v) for n,v in pre.items()]
 entries.append((b.symbol_address('sine_quadrant_resource'),b.words(0,0x9000)))
 for n,v in pre.items():
  if n in private or n in ('Dx8','Dy8','SowTab','RT3','RT5','hole_border_tile_ids','IdealCaste','MapMode','MapPlane2EditTab','GameSpeed','gGameNeedsSaving','modeLevelDefaults','casteLevelDefaults','modeSetLevels','casteSetLevels'):
   assert vm.read(address(n),len(v))==v, (n,vm.read(address(n),len(v)),v)
 cbs={k:b.Callback(0,lambda *_:None,pop=4 if k=='win_GetObjRect' else 0) for k in ('win_GetObjRect','gr_BitMapSize','win_ModeControlChanged','win_CasteControlChanged','InvalEuMap','ZapEuMapAt','myBeginSound','edit_load_terrain_tiles')}
 if fn=='NewGame':
  vm.game_type=args[0]
  entries.append((address('gGameNeedsSaving'),b.words(1)))
  cbs.update({k:b.Callback(0,lambda *_:None) for k in 'DoScenario SetEditWinTitle OpenCasteWindow OpenModeWindow OpenEditWindow SetMapTitle win_IsWinOpen win_is_zoomed WinPrintf EditMessage clip_SetWin clip_Off win_MakeGroupUnselected win_MakeObjSelected win_SetObjSelectedState SetMenuEntries UpdateEdit'.split()})
 c=b.Case(str(args),args=[1] if fn=='NewGame' else [] if fn=='RandYard' else list(args[1:]),writes=entries,callbacks=cbs,return_kind='void',max_instructions=10000000,max_blocks=1000000)
 result=vm.run(c)
 differences=[]
 for n,v in expected.items():
  actual=vm.read(address(n),len(v))
  if actual!=v:
   diff=[(i,x,y) for i,(x,y) in enumerate(zip(actual,v)) if x!=y]
   differences.append((n,len(diff),diff[:2]))
 print(fn,args, 'bindings',len(pre),'bytes',sum(map(len,pre.values())), 'blocks',result['blocks'], 'effects',vm.effects,'differences',len(differences),differences[:12],flush=True)
 assert not differences
if __name__=='__main__':
 for case in sys.argv[1:]:compare(*map(int,case.split(',')))

