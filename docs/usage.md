# hajimu_python の仕様と使用例

`エラー情報 / error_info()` はエラーがなければ `[]`、あれば
`["hajimu_python", 種別, コード, 説明]` を返します。種別は "operation"、個別コードのない場合は空文字列です。
通常のAPIを次に呼び出す前に取得してください。`last_error()` と同様、照会だけではエラーは消えません。

[READMEに戻る](../README.md)

呼出/call(モジュール,関数名,位置引数配列)、名前付き呼出/call_kw(モジュール,関数名,位置引数配列,[[名前,値],...])、版/version()。信頼できるコードだけに使用してください。同じプロセス内で実行し、サンドボックスではありません。リストとタプルは配列、辞書はキーと値のペア配列に変換します（0.1.0の文字列返却から変更）。深さ32未満・100万要素まで。大きな整数とその他のオブジェクトは文字列化。Noneと失敗はエラー文字列で区別します。

ビルドには python3-config --includes が必要です。実行時には通常版のCPython 3.10～3.14と対応する標準ライブラリが必要です。初回呼び出しで新しい版から順に探索します（HomebrewのFramework、Linuxのlibpython3.x.so.1.0、WindowsのPATH上のpython3xx.dll）。特定の版に固定する場合は、信頼できる共有ライブラリの絶対パスを HAJIMU_PYTHON_LIBRARY に指定してください。PYTHONHOME を設定する場合は必ず同一バージョンの環境を指定します。プロセス途中の切り替えはできません。

位置引数とキーワード引数の値は 1 回の呼び出しで合計 100 万要素までです。配列自体も1要素と数えます。戻り値の予算は別です。整数として渡せる数値でも、符号を持つ -0.0 は Python の float のまま渡します。

## Objects

[API 対応表 / Japanese and English names](../README.md#api)

`保持` と英語名が `_ref` で終わる操作は、数値のハンドルを返します。数値自体は通常の数なので、引数の中で元のオブジェクトを渡すときは `P["参照引数"](id)` を使います。従来の `{"$py": id}` も利用できます。ハンドルごとに最後に一度だけ解放します。

```jp
取り込む "hajimu_python" として P
変数 辞書番号 = P["保持"]({"列":[1,2]})
変数 列番号 = P["要素保持"](辞書番号,"列")
P["メソッド"](列番号,"append",[3])
表示(P["値"](辞書番号)["列"])
表示(P["呼出"]("builtins","sum",[P["参照引数"](列番号)]))
P["解放"](列番号)
P["解放"](辞書番号)
```

出力 / Output: `[1, 2, 3]`, `6`.

- `hold` and every `*_ref` return a process-local numeric ID, even for Python None. Release each ID once. This drops one strong reference, not necessarily the object itself. Call Python resource methods such as `close` separately. Never persist IDs or pass them between processes.
- A bare number remains a number. The single-key dictionary `{"$py": id}` is reserved inside converted values, including nested lists and kwargs values. To build a literal dictionary with that key, use `hold({})` then `set_item(id,"$py",value)`.
- 属性名は文字列、要素キーは Python の添字です。設定・解放は成功時に真。/ Attribute names are strings; item keys use Python indexing. Setters and release return true on success.
- 位置引数は配列、名前付き引数は辞書またはペア配列です。従来の `call` と `call_kw` は辞書をペア配列で返します。新しい値取得系は入れ子も含めて文字列キーの辞書を返します。整数キーなどは保持して要素取得してください。
- Pass positional arguments as an array and keyword arguments as a dictionary or name/value pairs. Legacy calls still return dictionaries as pairs. Native results from `value`, methods and getters require string dictionary keys recursively. For other keys, retain the object and use `get_item`. Lists and tuples become arrays; large integers and unsupported objects become strings. Use a ref operation to preserve their Python types.
- 失敗と None はどちらもヌルです。直後にエラーを確認してください。/ Check `last_error()` immediately: null with an empty error means None. The next operation clears the error. Released IDs are invalid. Use only trusted code; Python runs in-process without isolation.

## NumPy

選択した CPython に NumPy が必要です。/ NumPy is optional and must be installed in the selected CPython environment. Set `HAJIMU_PYTHON_LIBRARY` to its absolute shared library path before starting Hajimu.

```jp
取り込む "hajimu_python" として P
var a = P["call_ref"]("numpy","arange",[6])
var b = P["method_ref"](a,"reshape",[2,3])
print(P["get_attr"](b,"shape"))
var sums = P["method_kw_ref"](b,"sum",[],{"axis":1})
print(P["to_list"](sums))
P["release"](sums)
P["release"](b)
P["release"](a)
```

出力 / Output: `[2, 3]`, `[3, 12]`.

`配列化` は shape を検査してから tolist() を呼びます。0次元はスカラーです。ビューは元の配列とデータを共有することがあります。

`to_list` checks shape before calling Python's `tolist()`. It copies values, not dtype or strides. Rank zero yields a scalar. Keep handles for views and vectorized work. Arrays of rank 32 or higher, or over one million nodes including intermediate lists, are rejected. These conversion limits do not bound Python execution or allocations inside arbitrary methods. Examples assume success.

## Environment

```jp
取り込む "hajimu_python" として P
表示(P["環境診断"]()["version"])
表示(P["サイトパッケージ指定"]("/absolute/project/.venv/lib/python3.13/site-packages"))
表示(P["エラー"]())
表示(P["diagnose"]()["path"])
```

- 実行前にパスを実在する絶対パスへ変更します。Windows では例として `C:/project/.venv/Lib/site-packages`。信頼できるディレクトリに限定してください。新規パスは正規化して `sys.path` の先頭に追加し、同じ文字列が既にあれば順序を変えません。戻り値は真、失敗時はヌルです。
- Replace the example with a trusted absolute directory. New paths take priority and may shadow installed modules. Existing entries matching the canonical string stay in place. Call before importing: cached modules are not reloaded. No .pth files are processed by this operation. This does not activate a venv, change prefix, or switch interpreters.
- 仮想環境の有効化ではありません。既に読み込んだモジュールは切り替わらず、追加先の .pth も処理しません。親ディレクトリ名が `python3.X` なら実行中の版と照合します。ネイティブ拡張は版・OS・CPUを合わせてください。/ Only a conventional `python3.X` parent is version-checked. Ensure binary compatibility separately.
- `diagnose()` は辞書を返します。/ Returns a dictionary: `library` (loader path or name), `version`, `platform`, `executable` (embedded host possible), `prefix`, `base_prefix`, `path` (ordered sys.path), `handle_count` (live handles). 起動失敗時は `last_error()` を確認してください。/ If initialization fails, read `last_error()`.

## References and cleanup

```jp
取り込む "hajimu_python" として P
var h = P["hold"]([10,20])
var arg = P["ref_arg"](h)
print(P["call"]("builtins","sum",[arg]))
P["call"]("operator","truediv",[1,0])
print(P["例外詳細"]()["type"])
print(P["一括解放"]())
```

出力 / Output: `30`, `ZeroDivisionError`, `1`.

- `参照引数` は作成時と使用時にIDを検査します。参照用辞書自体は寿命を延ばしません。/ Use `ref_arg` in positional arguments, keyword values or nested containers. It validates the ID and returns the existing marker dictionary, not an ownership or security token. The bridge checks again and acquires a strong reference during conversion. A released marker fails even after new handles are created.
- `例外詳細` は直前のPython例外の型名・メッセージ・スタックを返します。/ `last_exception()` returns `type`, `message` and formatted `traceback` (possibly empty if formatting fails). Null means no Python exception, including bridge validation errors. Read it and `last_error()` in either order on the same thread before any other operation, including diagnostics or cleanup. 詳細にはパスやソース行が含まれます。/ Redact sensitive paths and source lines before sharing.
- `一括解放` はプラグイン全体の全ハンドルを無効化し、解放した件数を返します。共有利用時は個別解放を優先してください。/ `release_all()` returns the number of registry entries removed, not the number of objects destroyed. It affects all callers of this plugin, not just the current scope. It does not force garbage collection, close resources, undo path changes, or unload modules. Prefer individual release in shared sessions.

### 独立検証と製品の境界

[展示台の検証例](../examples/independent-check/)では、製品側 `app/` が
L字断面の展示台の寸法から体積・表面積を求めます。**その計算式ははじむのソースにあります。**
標準の二つの配布ファイル以外を持ち込まずに起動できます。
一方 `validation/` は、面を三角形に分けて別の計算方法から数値を照合する
開発者側のコードです。こちらでのみCPythonプラグインをロードします。

```sh
# まずプラグインをビルド。絶対パスで対象CLIを明示。
python3 examples/independent-check/check.py \
  --hajimu /absolute/path/to/nihongo --plugin "$PWD/hajimu_python.hjp"
# Blenderの独立mesh測定も行う場合: --blender /absolute/path/to/blender
# FreeCADのPartモジュールを使えるPythonを用意済みなら: --freecad-python /absolute/path/to/python
```

73ケースの同じ寸法を分離したプロセスに渡します。Blenderは多様体メッシュの
面積・符号付き体積、FreeCADは直方体の差分ソリッドで確認します。外部ツールを
指定しなければその検証は「未実行」で、合格には数えません。製品側の出荷ファイルは
許可リストとSHA-256で固定します。この検査は汎用のPython禁止サンドボックスではなく、
あくまでこのサンプルの配布内容を確認するものです。ハッシュ表の変更もソースと一緒にレビューしてください。
