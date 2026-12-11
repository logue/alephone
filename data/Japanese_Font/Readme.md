# AlephOne JP用フォントについて

AlephOne日本語版ではターミナルテキストなどゲーム内で使用するフォントは、以下のように日本語対応のフォントに差し替えて実装しています。

|ID |オリジナル版       |英語版                     |日本語版                   |備考
|---|-------------------|---------------------------|---------------------------|------------------------------------------
|4  |Monaco             |ProFontAO                  |DotGothic16                |HUD向けフォント
|22 |Courier            |Courier Prime              |源ノ等幅                   |汎用フォント（ターミナルテキストなどで使用）
|   |Courier(Bold)      |Courier Prime Bold         |源ノ等幅ボールド           |汎用ボールドフォント
|   |Courier(Italic)    |Courier Prime Italic       |源ノ等幅イタリック
|   |Courier(BoldItalic)|Courier Prime BoldItalic   |源ノ等幅イタリックボールド
|   |mono               |AlephSansMono-Bold         |AlephJPSansMono-Bold       |ダイアログ表示用フォント

AlephOne JPで使用できる文字は、Shift JISに含まれる文字のみです。このため、配布されているフォントをそのまま使用するのではなく、
[サブセットフォントメーカー](https://opentype.jp/subsetfontmk.htm)などで使用しない文字を削除して`bin2h`などのツールでttfをヘッダーファイル化します。これにより、フォントの容量が書体あたり1.6M程度になります。

これらのフォントの定義は、以下のソースで定義されています。

* SourceFiles/RenderOther/FontHandler.cpp - 122行目付近。Mac版Marathon2のFontリソースの定義へのTrueTypeフォントのマッピング
* SourceFiles/RenderOther/screen_drawing.cpp - 144行目付近。Mac版のMarathon2で使われていたFontリソースの定義
* SourceFiles/RenderOther/sdl_fonts.cpp - 100行目付近。ヘッダーファイル化したTrueTypeフォントのデータの読み込み

英語版では、HUDのテキストはボールドになっていますが、日本語版では文字のスペースの都合上、ボールドは解除しています。

また、ターミナルテキストなどで使われる源ノ等幅フォントには日本語の部分にイタリックがないため、FontForgeで15度傾けて再現しています。

英語圏向けシナリオを読み込ませたときのターミナルテキストの文字のレイアウトは概ね等しくなっています。

## AlephJPSansMono-Boldについて

ダイアログ表示用の書体で、次の3書体を合成しています（`AlephJPSansMonoLicense.txt` も参照）。

1. 欧文: `../AlephSansMono-Bold.ttf` を横75%に縮小し、半角幅（1/2em）の中央に配置
   （チェックボックス ☐ ☑ だけは元の形と幅のまま）
2. 和文: `MPLUS1Code-Bold.ttf`（[M+ FONTS](https://mplusfonts.github.io/) の等幅書体 M PLUS 1 Code）
3. 上記にないShift_JISの文字: `SourceHanMono-Bold.otf`（源ノ等幅）
   - 新しいM+には全角英数、半角カナ、ギリシャ・キリル文字、①などの記号、JIS第2水準漢字の一部がないため
   - 源ノ等幅の2/3em幅の文字は半角幅に縮め、矢印とダッシュは全角幅の中央に配置

ヒンティングは変形後の輪郭と合わないため削除しています。

### 生成方法

[fontTools](https://github.com/fonttools/fonttools) が必要です（macOS / Linux / Windows で動作）。

```sh
python3 -m pip install fonttools
python3 build_fonts.py aleph
```

次のファイルがまとめて更新されます。

* `AlephJPSansMono-Bold.ttf` - 合成したフォント（サブセット前）
* `Subset Font/AlephJPSansMono-Bold-subset.ttf` - Shift_JISの範囲にサブセット化したもの
* `../default_theme/resources/AlephJPSansMono-Bold.ttf` - テーマで使用するフォント
* `../../Source_Files/Misc/jp-fonts/AlephJPSansMono-Bold.h` - 組み込み用のヘッダーファイル

## Shift_JISの文字コード

AlephOneJPで使用できる文字は、原則的にはShift_JISの範囲のみです。
そのままフォントを入れると余計なグリフも含まれてしまうため、ヘッダーファイル化する前にサブセット化を実行してください。

実際使用できる文字は、[Shift_JIS Character code.txt]にまとめてあります。

※純粋なShift_JISではなく、☐と☑のようなシステムで使用する文字と、①や㍻のような機種依存ではない拡張文字も含まれます。

このテキストファイルを[サブセットフォントメーカー](https://opentype.jp/subsetfontmk.htm)に読み込ませて必要な書体のみを抽出して使用します。

## ヘッダーファイル化

`build_fonts.py header` で、Shift_JISの範囲へのサブセット化とヘッダーファイル化を一度に行えます。
出力形式は従来の `bin2h -cz` と同じです（バイト配列の末尾にNULを付け、`変数名_size` にサイズを出力）。

```sh
python3 build_fonts.py header [対象ファイル名] [変数名] [出力先ファイル名].h
python3 build_fonts.py header SourceHanMono-Regular.otf SourceHanMonoRegular ../../Source_Files/Misc/jp-fonts/SourceHanMono-Regular.h
```

従来の手順（[サブセットフォントメーカー](https://opentype.jp/subsetfontmk.htm)でサブセット化し、`Subset Font/bin2h.exe` で変換）も引き続き使えます。

```cmd
bin2h.exe -cz SourceHanMonoRegular <SourceHanMono-Regular-subset.otf> SourceHanMono-Regular.h
```

## リンク

* フォント
  * [M+ FONTS](https://mplusfonts.github.io/)（[GitHub](https://github.com/coz-m/MPLUS_FONTS)）
  * [源ノ等幅](https://github.com/adobe-fonts/source-han-mono)
  * [DotGothic16](https://github.com/fontworks-fonts/DotGothic16)
* ツール
  * [fontTools](https://github.com/fonttools/fonttools)
  * [FontForge](https://fontforge.sf.net/)
  * [サブセットフォントメーカー](https://opentype.jp/subsetfontmk.htm)
