"""はじむ v1.5.2 の公開 API を一時ディレクトリでテストする。"""
import pathlib
import subprocess
import sys
import textwrap
import tempfile
ROOT = pathlib.Path(__file__).resolve().parents[1]
RUNTIME = pathlib.Path(sys.argv[1]).resolve()
PLUGIN = pathlib.Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else ROOT / "hajimu_python.hjp"


def run(cwd, source, expected, *, env=None):
    program = cwd / "regression.jp"
    program.write_text(f'取り込む "{PLUGIN.as_posix()}" として P\n' + textwrap.dedent(source), encoding="utf-8")
    r = subprocess.run([RUNTIME, program], cwd=cwd, env=env,
                       capture_output=True, encoding="utf-8", timeout=60)
    assert not r.returncode and r.stdout.splitlines() == expected, (r.stdout, r.stderr, expected)


with tempfile.TemporaryDirectory() as tmp:
    d = pathlib.Path(tmp)
    run(d, """
    print(P["call"]("math","copysign",[1,-0.0]))
    print(P["call"]("math","copysign",[1,0.0]))
    print(P["call"]("math","comb",[5,2]))
    var kwargs = P["call_kw"]("builtins","dict",[],[["key",[0,-1,2]]])
    print(kwargs[0][1])
    P["call_kw"]("builtins","dict",[],[["key",0],["key",1]])
    print(P["last_error"]()!="")
    """, ["-1", "1", "10", "[0, -1, 2]", "真"])
print("PASS public API regressions")
