"""Copy and run a fixed reviewed two-file product; independently measure with dev-only tools."""
import argparse,hashlib,json,math,os,pathlib,random,re,shutil,subprocess,tempfile
p=argparse.ArgumentParser()
p.add_argument('--hajimu',required=True,type=pathlib.Path)
p.add_argument('--plugin',required=True,type=pathlib.Path)
p.add_argument('--blender',type=pathlib.Path)
p.add_argument('--freecad-python',type=pathlib.Path)
args=p.parse_args()
if not __debug__:
    raise RuntimeError("Run without -O: test assertions must be enabled")
ROOT=pathlib.Path(__file__).resolve().parent
runtime=args.hajimu.resolve(strict=True);plugin=args.plugin.resolve(strict=True)

def execute(cmd,env=None):
    return subprocess.run(list(map(str,cmd)),check=True,capture_output=True,text=True,env=env,timeout=75)

def send(script,path,env):
    path.write_text(script)
    return execute([runtime,path],env).stdout.splitlines()

def stage_release(target):
    # This is the allowlist for this example ONLY, not a parser/sandbox for arbitrary Hajimu.
    m=json.loads((ROOT/'app-manifest.json').read_text())
    if m.get('schema')!=1 or set(m.get('files',{}))!={'main.jp','measure.jp'}:
        raise ValueError('unexpected shipping manifest')
    source=ROOT/'app'
    if set(f.name for f in source.iterdir())!=set(m['files']):
        raise ValueError('unreviewed product input')
    for n,h in m['files'].items():
        src=source/n
        if src.is_symlink() or not src.is_file() or hashlib.sha256(src.read_bytes()).hexdigest()!=h:
            raise ValueError('unreviewed source bytes: '+n)
        shutil.copyfile(src,target/n)

rng=random.Random(14783)
# Exactly representable dyadic dimensions permit exact comparisons inside old interpreters.
cases=[[10,20,2,3,30]]+[[w,h,rng.randint(1,2*w-1)/2,rng.randint(1,2*h-1)/2,rng.randint(1,96)/2]
                          for w,h in ((rng.randint(3,60),rng.randint(3,60)) for _ in range(72))]
with tempfile.TemporaryDirectory() as tmp:
    t=pathlib.Path(tmp);app=t/'product';app.mkdir();dev=t/'verification';dev.mkdir();stage_release(app)
    home=t/'empty-home';home.mkdir()
    e=dict(os.environ,HOME=str(home));e.pop('PYTHONPATH',None);e.pop('PYTHONHOME',None)
    # Some deployments use an explicitly selected Python; it is deliberately unavailable here.
    e['HAJIMU_PYTHON_LIBRARY']=str(t/'absent-library')
    witness=dict(e)
    if os.sys.platform=='darwin':witness['DYLD_PRINT_LIBRARIES']='1'
    if os.sys.platform.startswith('linux'):witness['LD_DEBUG']='libs'
    shipped=execute([runtime,app/'main.jp'],witness)
    assert shipped.stdout.splitlines()==['1928','1920'],shipped.stdout
    if os.sys.platform in ('darwin','linux'):
        assert len(shipped.stderr.splitlines())>=2,'loader trace unavailable'
        assert not re.search(r'libpython|/Python(?:\s|$)|hajimu_python\.hjp',shipped.stderr,re.I), 'unexpected Python product dependency'
    # Extra test driver is outside the two shipped source files.
    exp=[[2*(w*y+x*(h-y))+2*(w+h)*d,(w*y+x*(h-y))*d] for w,h,x,y,d in cases]
    lines=['取り込む '+json.dumps(str(app/'measure.jp'))+' として M']
    for dims,expected in zip(cases,exp):
        lines+=['var r=M["exhibit_measure"]('+','.join(map(str,dims))+')',
                f'if not r["ok"] or r["areaMM2"]!={expected[0]} or r["volumeMM3"]!={expected[1]} then','    throw "measure mismatch"','end']
    lines+=['if M["exhibit_measure"](10,20,10,3,30)["ok"] then','    throw "degenerate input accepted"','end','print("PRODUCT PASS")']
    assert send('\n'.join(lines),dev/'checks.jp',e)==['PRODUCT PASS']
    # Separate interpreter process with its own dev-only, explicit, trusted oracle.
    lines=['取り込む '+json.dumps(str(plugin))+' として P','P["use_site_packages"]('+json.dumps(str(ROOT/'validation'))+')']
    for dims,expected in zip(cases,exp):
        lines+=['var r=P["call"]("mesh_oracle","measure",'+json.dumps(dims)+')',
                f'if r==null or abs(r[0]-{expected[0]})>0.0000001 or abs(r[1]-{expected[1]})>0.0000001 then','    throw "mesh oracle mismatch"','end']
    lines+=['print("CPYTHON PASS")']
    with_env=dict(os.environ,PYTHONDONTWRITEBYTECODE='1')
    assert send('\n'.join(lines),dev/'mesh.jp',with_env)==['CPYTHON PASS']
    casefile=dev/'cases.json';casefile.write_text(json.dumps(cases))
    observed=['Hajimu standalone','out-of-product CPython mesh']
    for name,cmd in [('Blender',([args.blender,'--background','--factory-startup','--disable-autoexec','--python-exit-code','1','--python',ROOT/'validation/blender_oracle.py','--',casefile] if args.blender else [])),
                     ('FreeCAD',([args.freecad_python,ROOT/'validation/freecad_oracle.py',casefile] if args.freecad_python else []))]:
        if not cmd:continue
        output=execute(cmd,with_env).stdout
        data=json.loads(next(x[len('ORACLE_JSON='):] for x in output.splitlines() if x.startswith('ORACLE_JSON=')))
        assert len(data)==len(exp) and all(math.isclose(x,y,rel_tol=3e-6,abs_tol=1e-6) for pair,expected in zip(data,exp) for x,y in zip(pair,expected)),name
        observed.append(name)
print(json.dumps({'cases':len(cases),'shippedFiles':sorted(m for m in ('main.jp','measure.jp')),'observed':observed,'loaderTraceExamined':os.sys.platform in ('darwin','linux')}))
