"""はじむ v1.5.2 の公開 API を一時ディレクトリでテストする。"""
import argparse
import os
import sys
import sysconfig
import json
import venv
import pathlib
import subprocess
import textwrap
import tempfile
ROOT = pathlib.Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("runtime", type=pathlib.Path)
parser.add_argument("plugin", type=pathlib.Path, nargs="?", default=ROOT / "hajimu_python.hjp")
parser.add_argument("--numpy", action="store_true")
parser.add_argument("--venv", action="store_true")
options = parser.parse_args()
RUNTIME = options.runtime.resolve()
PLUGIN = options.plugin.resolve()

# venvを生成したPythonと同じ処理系をテスト子プロセスに指定する。
# 利用者が明示したライブラリを別の版に差し替えない。
if (options.venv or options.numpy) and "HAJIMU_PYTHON_LIBRARY" not in os.environ:
    base = pathlib.Path(sys.base_prefix)
    major, minor = sys.version_info[:2]
    candidates = [
        base / "Python",
        base / f"python{major}{minor}.dll",
        pathlib.Path(sysconfig.get_config_var("LIBDIR") or base / "lib") /
        (sysconfig.get_config_var("LDLIBRARY") or ""),
    ]
    for library in candidates:
        if library.is_file() and library.suffix != ".a":
            os.environ["HAJIMU_PYTHON_LIBRARY"] = str(library.resolve())
            print("Testing CPython:", library.resolve())
            break


def run(cwd, source, expected, *, env=None):
    program = cwd / "regression.jp"
    program.write_text(f'取り込む "{PLUGIN.as_posix()}" として P\n' + textwrap.dedent(source), encoding="utf-8")
    r = subprocess.run([RUNTIME, program], cwd=cwd, env=env,
                       capture_output=True, encoding="utf-8", timeout=60)
    assert not r.returncode and (expected is None or r.stdout.splitlines() == expected), (r.stdout, r.stderr, expected)
    return r.stdout.strip()


with tempfile.TemporaryDirectory(dir=ROOT) as tmp:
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
    run(d, """
    var h = P["保持"]({"日本": {"x": [1,2]}})
    var child = P["要素保持"](h,"日本")
    var xs = P["get_item_ref"](child,"x")
    P["メソッド"](xs,"append",[3])
    print(P["last_error"]()=="")
    print(P["value"](h)["日本"]["x"])
    print(P["要素設定"](child,"b",{"$py":xs}))
    print(P["解放"](xs))
    print(P["get_item"](child,"b"))
    P["release"](xs)
    print(P["エラー"]()!="")
    P["call"]("builtins","len",[{"$py":xs}])
    print(P["last_error"]()!="")
    print(P["呼出"]("builtins","len",[{"$py":child}]))
    print(P["release"](child))
    print(P["release"](h))
    """, ["真", "[1, 2, 3]", "真", "真", "[1, 2, 3]", "真", "真", "2", "真", "真"])

    run(d, """
    var ns = P["名前付き保持呼出"]("types","SimpleNamespace",[],{"x":3})
    print(P["属性取得"](ns,"x"))
    print(P["set_attr"](ns,"x",[5,4]))
    var ls = P["属性保持"](ns,"x")
    P["method_kw"](ls,"sort",[],{"reverse":偽})
    print(P["get_attr"](ns,"x"))
    P["method"](ns,"missing",[])
    print(P["last_error"]()!="")
    print(P["release"](ls))
    print(P["release"](ns))
    """, ["3","真","[4, 5]","真","真","真"])

    run(d, """
    var h = P["call_ref"]("builtins","dict",[[[1,"a"]]])
    P["値"](h)
    print(P["last_error"]()!="")
    print(P["要素取得"](h,1))
    print(P["release"](h))
    var cycle = P["hold"]([])
    P["method"](cycle,"append",[{"$py":cycle}])
    P["value"](cycle)
    print(P["last_error"]()!="")
    P["method"](cycle,"clear",[])
    print(P["release"](cycle))
    """, ["真","a","真","真","真"])

    run(d, """
    var h = P["hold"]([3,4])
    var arg = P["参照引数"](h)
    print(P["call"]("builtins","sum",[arg]))
    print(P["call"]("operator","is_",[arg,P["ref_arg"](h)]))
    var ns = P["call_kw_ref"]("types","SimpleNamespace",[],{"x":arg})
    var child = P["get_attr_ref"](ns,"x")
    P["method"](child,"append",[5])
    print(P["value"](h))
    print(P["環境診断"]()["handle_count"])
    print(P["一括解放"]())
    print(P["release_all"]())
    var fresh = P["hold"]([99])
    P["call"]("builtins","sum",[arg])
    print(P["last_error"]()!="")
    P["ref_arg"](h)
    print(P["last_error"]()!="")
    print(P["diagnose"]()["handle_count"])
    print(P["release"](fresh))
    """, ["7","真","[3, 4, 5]","3","3","0","真","真","1","真"])

    run(d, """
    P["call"]("operator","truediv",[1,0])
    print(P["last_exception"]()["type"])
    print(P["例外詳細"]()["message"]==P["last_error"]())
    P["call"]("math","sqrt",[4])
    print(P["last_exception"]()==P["call"]("operator","setitem",[[1],0,2]))
    P["use_site_packages"](".")
    print(P["last_error"]()!="")
    """, ["ZeroDivisionError","真","真","真"])

    if options.venv:
        version = run(d, 'print(P["version"]())', None)
        if not version.startswith(f"{sys.version_info.major}.{sys.version_info.minor}."):
            raise RuntimeError(f"venv: {sys.version}; plugin: {version}. "
                               "HAJIMU_PYTHON_LIBRARY に対応する共有ライブラリを指定してください")
        root = d / "test env 日本"
        venv.EnvBuilder(with_pip=False).create(root)
        site, = root.rglob("site-packages")
        (site / "hajimu_venv_probe.py").write_text(
            "def identity(x): return x\ndef fail(): raise ValueError('検証用')\n",
            encoding="utf-8")
        wrong = d / "python3.99" / "site-packages"
        wrong.mkdir(parents=True)
        path = json.dumps(str(site.resolve()), ensure_ascii=False)
        run(d, f"""
        P["call"]("hajimu_venv_probe","identity",[1])
        print(P["last_exception"]()["type"])
        P["use_site_packages"]({json.dumps(str(wrong.resolve()), ensure_ascii=False)})
        print(P["last_error"]()!="")
        print(P["サイトパッケージ指定"]({path}))
        var info = P["diagnose"]()
        print(info["library"]!="")
        print(info["path"][0]=={path})
        print(P["use_site_packages"]({path}))
        print(P["call"]("operator","countOf",[P["diagnose"]()["path"],{path}]))
        print(P["call"]("hajimu_venv_probe","identity",[42]))
        P["call"]("hajimu_venv_probe","fail",[])
        var detail = P["例外詳細"]()
        print(P["last_error"]())
        print(detail["type"])
        print(P["call"]("operator","contains",[detail["traceback"],"hajimu_venv_probe.py"]))
        """, ["ModuleNotFoundError","真","真","真","真","真","1","42","検証用","ValueError","真"])
        print("PASS venv")

    if options.numpy:
        run(d, """
        var a = P["保持呼出"]("numpy","arange",[6])
        var b = P["method_ref"](a,"reshape",[2,3])
        print(P["get_attr"](b,"shape"))
        print(P["set_item"](a,0,10))
        print(P["配列化"](b))
        print(P["call"]("numpy","mean",[P["ref_arg"](b)])==25/6)
        var sums = P["名前付き保持メソッド"](b,"sum",[],[["axis",1]])
        print(P["to_list"](sums))
        var big = P["call_ref"]("numpy","empty",[[1000000,0]])
        P["to_list"](big)
        print(P["last_error"]()!="")
        print(P["release"](big))
        print(P["release"](a))
        print(P["release"](b))
        print(P["release"](sums))
        """, ["[2, 3]","真","[[10, 1, 2], [3, 4, 5]]","真","[13, 12]","真","真","真","真","真"])
        print("PASS NumPy")
print("PASS public API regressions")
