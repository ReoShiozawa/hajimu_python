# hajimu_python

CPython interoperability for Hajimu · [v0.3.2](https://github.com/ReoShiozawa/hajimu_python/releases/tag/v0.3.2) · [API](#api) · [技術資料](docs/usage.md) · [変更履歴](CHANGELOG.md)

はじむのプロセス内でPythonの関数を呼びます。標準ライブラリのほか、選択した環境に入っているモジュールが対象です。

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
| `版` | `version()` |
| `エラー` | `last_error()` |

失敗時は次の操作の前に `P["エラー"]()` を確認してください。通常の戻り値が偽、空配列、0の場合と区別できます。制限とデータ形式は[技術資料](docs/usage.md)を参照してください。

## 開発とテスト

C++17、make、Python 3を使います。リポジトリ直下で実行してください。

```sh
make
python3 stress.py python /path/to/nihongo
python3 tests/regression.py /path/to/nihongo
```

修正PRには、変更前に失敗して変更後に成功する最小の例を添えてください。[不具合報告](https://github.com/ReoShiozawa/hajimu_python/issues/new)にはOS、はじむとパッケージの版、期待結果、実際の出力を記載し、認証情報や個人データは除いてください。

## ライセンス
[MIT License](LICENSE) © 2026 Reo Shiozawa。
[第三者の権利表示と再配布条件](THIRD_PARTY_NOTICES.txt)も参照してください。
