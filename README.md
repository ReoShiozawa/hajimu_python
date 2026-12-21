# hajimu_python 0.3.0

はじむ v1.5.2向け。単一スレッドで使用し、失敗時は直後に「エラー」または last_error() を呼びます。

呼出/call(モジュール,関数名,位置引数配列)、名前付き呼出/call_kw(モジュール,関数名,位置引数配列,[[名前,値],...])、版/version()。信頼できるコードだけに使用してください。同じプロセス内で実行し、サンドボックスではありません。リストとタプルは配列、辞書はキーと値のペア配列に変換します（0.1.0の文字列返却から変更）。深さ32未満・100万要素まで。大きな整数とその他のオブジェクトは文字列化。Noneと失敗はエラー文字列で区別します。

ビルドには python3-config --embed が必要です。配布版はmacOSでHomebrew python@3.13、Ubuntu 24.04でlibpython3.12、WindowsでMSYS2 UCRT64のPythonに依存します。PYTHONHOMEやPATHは対応する環境に合わせてください。

## 検証

C++17とmakeでビルド。WindowsはMSYS2 UCRT64。はじむ本体を指定して次のコマンドを実行します。

```sh
make
python3 stress.py python /path/to/nihongo
```

[はじむの実行例](example.jp) はローカルの .hjp を読み込みます。公式パッケージ導入後は取り込み先を "hajimu_python" に変更してください。
