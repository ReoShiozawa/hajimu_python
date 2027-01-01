# hajimu_python

CPython interoperability for Hajimu · [v0.4.0](https://github.com/ReoShiozawa/hajimu_python/releases/tag/v0.4.0) · [API](#api) · [技術資料](docs/usage.md) · [変更履歴](CHANGELOG.md)

はじむのプロセス内でPythonの関数を呼びます。標準ライブラリのほか、選択した環境に入っているモジュールが対象です。

v0.4.0では Python オブジェクトを保持して操作できます。[日本語・英語の使用例 / Object and NumPy guide](docs/usage.md#objects)

## 導入

[はじむ](https://github.com/ReoShiozawa/hajimu) v1.5.2 と最新の署名付き公式レジストリで確認しています。対象は macOS arm64、Ubuntu 24.04 x64、Windows x64 です。

```sh
# 新しいディレクトリでのみ初期化
hajimu pkg init
hajimu pkg add hajimu_python
hajimu pkg audit
```

既存プロジェクトは初期化せず、更新時は `hajimu pkg update hajimu_python` を実行します。名前が見つからない場合は[公式一覧の更新と実行環境の準備](https://github.com/ReoShiozawa/hajimu/blob/main/docs/PACKAGE_MANAGEMENT_V2.md)を確認してください。

| macOS | Ubuntu 24.04 | Windows・MSYS2 UCRT64 |
|---|---|---|
| `brew install python@3.13` | `apt install python3-dev` | `pacman -S --needed mingw-w64-ucrt-x86_64-python` |

ソースビルド用の開発ファイルも含みます。WindowsではUCRT64のbinをPATHに含めてください。

## 最初のプログラム

信頼できるモジュールに限定してください。サンドボックスではありません。CPythonの共有ライブラリと標準ライブラリの版を一致させます。

[examples/quickstart.jp](examples/quickstart.jp) をプロジェクト直下で `hajimu quickstart.jp` として実行します。

```jp
取り込む "hajimu_python" として P
表示(P["呼出"]("math","sqrt",[81]))
変数 result_list = P["名前付き呼出"]("builtins","sorted",[[1,3,2]],[["reverse",真]])
表示(result_list[0])
```

出力例：

```text
9
3
```

## API

日本語名と英語名は同じ関数です。引数の順序も共通です。

| 日本語 | 英語と引数 |
|---|---|
| `呼出` | `call(module, function, args)` |
| `名前付き呼出` | `call_kw(module, function, args, kwargs)` |
| `保持` | `hold(value)` |
| `保持呼出` / `名前付き保持呼出` | `call_ref(module, function, args)` / `call_kw_ref(module, function, args, kwargs)` |
| `メソッド` / `名前付きメソッド` | `method(id, name, args)` / `method_kw(id, name, args, kwargs)` |
| `保持メソッド` / `名前付き保持メソッド` | `method_ref(id, name, args)` / `method_kw_ref(id, name, args, kwargs)` |
| `属性取得` / `属性保持` / `属性設定` | `get_attr(id, name)` / `get_attr_ref(id, name)` / `set_attr(id, name, value)` |
| `要素取得` / `要素保持` / `要素設定` | `get_item(id, key)` / `get_item_ref(id, key)` / `set_item(id, key, value)` |
| `値` / `配列化` / `解放` | `value(id)` / `to_list(id)` / `release(id)` |
| `サイトパッケージ指定` | `use_site_packages(absolute_path)` |
| `環境診断` | `diagnose()` |
| `参照引数` | `ref_arg(id)` |
| `例外詳細` | `last_exception()` |
| `一括解放` | `release_all()` |
| `版` | `version()` |
| `エラー` | `last_error()` |

[仮想環境・診断・例外・一括解放 / Environment and cleanup](docs/usage.md#environment)

失敗時は次の操作の前に `P["エラー"]()` を確認してください。通常の戻り値が偽、空配列、0の場合と区別できます。制限とデータ形式は[技術資料](docs/usage.md)を参照してください。

## 開発とテスト

C++17、make、Python 3を使います。リポジトリ直下で実行してください。

`make` は従来どおりビルドのみです。`make test` はビルド後、ストレステストと標準回帰テストを順に実行します。
The default target remains `all`. Run both suites with `make test`; override the runtime path with `HAJIMU` if needed.

```sh
make
make test
# Alternative runtime path
make test HAJIMU=/path/to/nihongo
# Optional: selected CPython must have NumPy installed
python3 tests/regression.py /path/to/nihongo --numpy
# Optional: match python3 and the embedded CPython minor version
python3 tests/regression.py /path/to/nihongo --venv
```

修正PRには、変更前に失敗して変更後に成功する最小の例を添えてください。[不具合報告](https://github.com/ReoShiozawa/hajimu_python/issues/new)にはOS、はじむとパッケージの版、期待結果、実際の出力を記載し、認証情報や個人データは除いてください。

## ライセンス
[MIT License](LICENSE) © 2026 Reo Shiozawa。
[第三者の権利表示と再配布条件](THIRD_PARTY_NOTICES.txt)も参照してください。

[独立検証と製品の境界](docs/usage.md#独立検証と製品の境界)では、製品側をはじむだけで動かし、
開発時だけCPython・Blender・FreeCADの独立計算を足す構成を説明します。
