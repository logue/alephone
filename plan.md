# AlephOne 日本語対応版 上流マージ計画

## 概要

このプロジェクトは2020年ごろから開発が止まっている日本語対応版AlephOneを、上流リポジトリ（Aleph-One-Marathon/alephone）の最新版とマージする計画です。約5年分の上流の改善を取り込みながら、日本語対応機能を維持します。

**現在のバージョン:** Aleph One JP 1.4 (2021-04-08)  
**上流リポジトリ:** https://github.com/Aleph-One-Marathon/alephone

---

## 日本語対応の主要な変更点

### 1. 文字エンコーディング対応

**実装ファイル:**

- `Source_Files/Misc/converter.h`
- `Source_Files/Misc/converter.cpp`

**機能:**

- Shift_JIS ⇔ UTF-8 変換
- UTF-8 ⇔ UTF-16 変換
- 変換はすべて `SDL_iconv_string` で行う（Shift_JIS として不正なバイト列は MacRoman として読む）
- 2バイト文字（日本語）の検出関数

**関連する変更:**

- `Source_Files/shell.cpp` - `setlocale(LC_ALL, "")`を追加

### 2. 日本語フォント対応

**フォントディレクトリ:**

- `data/Japanese_Font/` - 日本語対応フォント一式

**使用フォント:**
| 用途 | オリジナル | 日本語版 |
|------|-----------|---------|
| HUD | Monaco/ProFontAO | DotGothic16 |
| ターミナル | Courier Prime | 源ノ等幅 (Source Han Mono) |
| ダイアログ | AlephSansMono-Bold | AlephJPSansMono-Bold |

**フォントヘッダー:**

- `Source_Files/RenderOther/jp-fonts/` 配下に7つのフォントヘッダー
  - `DotGothic16-Regular.h`
  - `SourceHanMono-Regular.h`
  - `AlephJPSansMono-Medium.h` / `Bold.h` / `RegularIt.h` / `BoldIt.h`
  - `AlephJPSerifMono-Bold.h`

**フォント読み込み:**

- `Source_Files/RenderOther/sdl_fonts.cpp` - 日本語フォントをインクルードし、フォントマッピングを定義

**文字コード範囲:**

- Shift_JISの範囲に限定（機種依存文字の一部も含む）
- サブセット化により各フォント約1.6MB程度に最適化

### 3. UIの日本語化

**翻訳の仕組み:**

- `JP_TEXT("English", "日本語")`（`Source_Files/CSeries/cseries.h`）- `ENABLE_JAPANESE` 定義時のみ日本語の文字列になるマクロ。
  英語版は上流と同じ文字列のまま。UI文字列は原則これで書く
- 文字列はすべて UTF-8（日本語版は内部で UTF-8 として描画。シナリオ由来の Shift_JIS は `converter.cpp` で変換）
- 上流のマージで文字列がコンフリクトしたら、上流の英語文を `JP_TEXT` の第1引数に入れ、日本語を残す

**翻訳（文字列）を含むファイル:**

| ファイル | 内容 | 方式 |
|---|---|---|
| `Source_Files/Misc/DefaultStringSets_ja.h` | エラーメッセージ、メニュー項目、ネットワーク・進捗メッセージ、キー名、チーム色などの文字列表（STR#） | `DefaultStringSets.cpp` から `#ifdef ENABLE_JAPANESE` で読み込み |
| `Source_Files/Misc/preferences.cpp` | 設定画面（グラフィック、サウンド、操作、マウス、コントローラー、プラグイン、環境など） | `JP_TEXT`（約240） |
| `Source_Files/Network/network_dialogs.cpp` | ネットゲームの集合・参加ダイアログ、ゲーム後の結果画面 | `JP_TEXT` |
| `Source_Files/Misc/preference_dialogs.cpp` | OpenGL 詳細設定ダイアログ（テクスチャフィルタなど） | `JP_TEXT` |
| `Source_Files/Misc/sdl_widgets.cpp` | ウィジェットの共通文字列（色選択、ボタン、キー割り当ての「なし」など） | `JP_TEXT` |
| `Source_Files/Misc/interface.cpp` | 終了確認、ゲーム再開ダイアログ、About 画面（「日本語化」タブとスタッフ一覧は `#ifdef`） | `JP_TEXT` ＋ `#ifdef` |
| `Source_Files/Files/FileHandler.cpp` | ファイル選択・保存ダイアログ（並べ替え、保存ゲーム／フィルムを開く など） | `JP_TEXT` |
| `Source_Files/shell_options.cpp` | コマンドラインのヘルプ（`--help`） | `JP_TEXT` |
| `Source_Files/main.cpp` | 起動時のバナー（ライセンス表示）、致命的エラーのログ | `JP_TEXT` |
| `Source_Files/shell.cpp` | 初期化エラー、無題レベル名、隠しメッセージ（「宣誓」） | `JP_TEXT` |
| `Source_Files/Misc/preferences_widgets_sdl.cpp` | 設定画面用ウィジェット（プラグイン一覧の状態表示など） | `JP_TEXT` |
| `Source_Files/CSeries/csalerts_sdl.cpp` | 情報・警告・エラーダイアログ、シナリオ選択（Windows/Linux） | `JP_TEXT` |
| `Source_Files/Files/preprocess_map_sdl.cpp` | ゲーム保存の結果メッセージ（保存しました／失敗しました） | `JP_TEXT` |
| `Source_Files/XML/QuickSave.cpp` | セーブデータの選択・名前変更・削除ダイアログ | `JP_TEXT` |
| `Source_Files/Network/Metaserver/SdlMetaserverClientUi.cpp` | インターネットゲームの一覧、ゲーム情報ダイアログ | `JP_TEXT` |
| `Source_Files/Network/Metaserver/metaserver_dialogs.cpp`（一部） | ルームの入退室・切断メッセージ | `JP_TEXT` |
| `Source_Files/Network/network_dialog_widgets_sdl.cpp`（一部） | レベル選択ダイアログ | `JP_TEXT` |
| `Source_Files/Network/network.cpp`、`GameWorld/player.cpp`、`GameWorld/devices.cpp` | ゲーム中のメッセージ（切断、復活、無視リスト、ゲーム保存） | `JP_TEXT` |
| `Source_Files/CSeries/csalerts.mm` | macOS のエラーダイアログ、シナリオ選択パネル | 直書き（※） |
| `Source_Files/Misc/Statistics.cpp` | 統計情報アップロード中のダイアログ | 直書き（※） |
| `Source_Files/Network/Metaserver/metaserver_dialogs.cpp` | 更新案内、メタサーバーに登録するゲーム名など | 直書き（※） |
| `Source_Files/Network/network_dialog_widgets_sdl.cpp` | ゲーム一覧の「（募集中）」表記 | 直書き（※） |
| `data/Carnage_Messages.mml` | 撃破メッセージの武器名 | 日本語版専用データ |
| `data/default_theme/Plugin.xml` | テーマ名・説明 | 日本語版専用データ |

※ 直書きの箇所は `JP_TEXT` 化されておらず、英語版でも日本語が表示される（要対応）。

**関連する日本語版専用の処理（文字列ではないもの）:**

- `Source_Files/CSeries/converter.cpp/h` - Shift_JIS ⇔ UTF-8 変換
- `Source_Files/RenderOther/sdl_fonts.cpp`、`FontHandler.cpp`、`computer_interface.cpp` - 日本語フォントの組み込みと描画、ターミナルの折り返し
- `Source_Files/XML/InfoTree.cpp` - 設定ファイルの文字列の Shift_JIS 変換
- `Source_Files/Misc/jp-fonts/*.h`、`data/default_theme/resources/AlephJPSansMono-Bold.ttf` - 日本語フォント（`data/Japanese_Font/Readme.md` 参照）

**未翻訳（意図的に英語のまま）:**

- キー名・ショートカット表記（Escape、Cmd-Return など）、製品名（OpenGL、Direct3D、Marathon 2 など）、単位（ms）
- 開発者向けのコンソール・Lua デバッグメッセージ

**日本語化スタッフ:**

- Logue
- Pfhore (ookawa_mi)
- marathon
- HogePiyo (EviHoge)
- saiten

### 4. ビルドシステムの変更

**configure.ac:**

- プロジェクト名を "Aleph One JP" に変更
- 文字コード変換は SDL_iconv_string に統一したため、Boost.Locale と iconv の直接チェックは不要（SDL 側が iconv 付きでビルドされている必要がある）

**Makefile.am:**

- `Source_Files/Makefile.am` - `Japanese_Font`配下のフォントファイルをdistに追加

**Xcode プロジェクト:**

- `Xcode/AlephOneJP.xcodeproj` - `converter.h/cpp` を libalephone / libalephonesteam に追加（`-liconv` は SDL2 が使う）
- ローカライゼーションに "Japanese" を追加

**vcpkg:**

- `vcpkg/ports/sdl2` - SDL2 の overlay port。macOS / Windows で `SDL_SYSTEM_ICONV=ON` にし、MSVC 向けに libiconv を使うパッチ（`msvc-iconv.patch`）を当てる。`vcpkg-configuration.json` の `overlay-ports` で有効化
- `vcpkg.json` から `boost-locale` と `libiconv` を削除（libiconv は SDL2 の依存として入る）

**Windows Visual Studio:**

- `Source_Files/AlephOne.vcxproj.filters` にconverter関連ファイルの参照

---

## コンフリクトが予想される主要ファイル

### 高リスク（大規模な変更）

1. **`Source_Files/RenderOther/sdl_fonts.cpp`**
   - フォントシステム全体が変更されている
   - 日本語フォントヘッダーのインクルード
   - フォントマッピング処理の追加

2. **`Source_Files/Misc/DefaultStringSets.cpp`**
   - 全文が日本語化

3. **`Source_Files/Misc/interface.cpp`**
   - About画面の構造変更
   - 日本語化タブの追加

4. **`Source_Files/shell.cpp`**
   - クレジット表示とロケール設定
   - `converter.h`のインクルード

5. **`configure.ac`**
   - プロジェクト名と依存関係の変更

### 中リスク（部分的な変更）

6. **`Source_Files/Makefile.am`**
   - 配布ファイルリスト

7. **`data/default_theme/`配下のテーマファイル**
   - `Plugin.xml`
   - `resources/Themes.mml`

8. **Xcodeプロジェクト設定**
   - `Xcode/AlephOneJP.xcodeproj/project.pbxproj`（旧 `PBProjects/`）

---

## マージ戦略

### 推奨アプローチ: 機能別ブランチ戦略

```
上流最新版
    ↓
[Phase 1] エンコーディング層の追加
    - converter.h/cpp の追加
    - Boost.Locale依存の追加（条件付き）
    ↓
[Phase 2] 日本語フォント対応
    - jp-fonts/ヘッダー追加
    - sdl_fonts.cpp の拡張（条件付きコンパイル）
    - Japanese_Font/ディレクトリ追加
    ↓
[Phase 3] UI日本語化（オプション機能として）
    - DefaultStringSets.cpp
    - interface.cpp
    - shell.cpp
    - テーマファイル
    ↓
[Phase 4] 統合とテスト
```

### Phase 1: 基盤準備（低コンフリクト）

1. converter層を独立したモジュールとして追加
2. ビルドシステムにBoost.Locale依存を条件付きで追加
3. `#ifdef ENABLE_JAPANESE`でコンパイル時に切り替え可能に

**具体的なタスク:**

- [x] 上流リポジトリをremoteに追加: `git remote add upstream https://github.com/Aleph-One-Marathon/alephone.git`
- [x] 最新版をfetch: `git fetch upstream`
- [x] 差分を確認: `git diff upstream/master`
- [x] `converter.h/cpp`に条件付きコンパイルのガードを追加
- [x] `configure.ac`に`--enable-japanese`オプションを追加

### Phase 2: フォント対応（中コンフリクト）

1. jp-fontsディレクトリとヘッダーファイルを追加
2. sdl_fonts.cppの拡張を条件付きコンパイルで実装
3. Japanese_Fontディレクトリを追加

**具体的なタスク:**

- [x] `sdl_fonts.cpp`の日本語フォント関連コードを`#ifdef ENABLE_JAPANESE`で保護
- [x] `Makefile.am`でJapanese_Fontを条件付きで配布リストに追加
- [x] Xcodeプロジェクトに条件付きコンパイル設定を追加

### Phase 3: UI日本語化（高コンフリクト）

1. DefaultStringSetsを言語別に分離（将来的な拡張性のため）
2. interface.cppの日本語化タブをローカライゼーション機能として実装
3. テーマの日本語化を条件付きで適用

**具体的なタスク:**

- [x] `DefaultStringSets.cpp`の日本語文字列 - 上流版を採用（英語UI）
- [x] `interface.cpp`のAbout画面 - 上流版を採用
- [x] `shell.cpp`のクレジット表示 - 日本語ロケール設定のみ保持
- [ ] テーマファイルの日本語化を別ファイルとして分離（オプション、後回し）

### Phase 4: 上流マージと統合

1. 作業ブランチで上流masterをマージ
2. コンフリクトを段階的に解決
3. 全プラットフォームでビルドテスト
4. 動作確認

**具体的なタスク:**

- [x] マージブランチを作成: `git checkout -b merge-upstream-2026`
- [x] 上流をマージ: `git merge upstream/master`
- [x] コンフリクト解決（computer_interface.cpp、FontHandler保持、UI翻訳は上流版）
- [x] マージコミット完了 (3767346f)
- [x] macOSでビルドテスト（Xcode / arm64 Release ビルド成功 2026-07-03）
- [ ] Linuxでビルドテスト（可能であれば）
- [ ] Windowsでビルドテスト（可能であれば）
- [ ] 日本語版として動作確認（--help起動確認済み、ゲーム内表示は未確認）
- [ ] 英語版（ENABLE_JAPANESE未定義）として動作確認

---

## ビルド方法

### macOS（推奨: vcpkg + Xcode）

上流プロジェクトは現在vcpkgを使用して依存ライブラリを管理しています。

#### 1. vcpkgで依存関係をビルド

```bash
cd vcpkg
./install-arm-osx.sh  # Apple Siliconの場合
# または
./install-x64-osx.sh  # Intel Macの場合
```

これにより以下がビルドされます：

- Boost (algorithm, uuid, property-tree, iostreams, filesystem, lockfree, dll, **locale**)
- SDL2, SDL2_ttf, SDL2_image
- OpenAL, libsndfile
- asio, zziplib, miniupnpc
- **libiconv** (Shift_JIS変換用)
- その他

ビルドされたライブラリは `vcpkg/installed-arm64-osx/` に静的ライブラリとして配置されます。

#### 2. Xcodeでビルド（推奨）

```bash
open Xcode/AlephOneJP.xcodeproj
```

Xcodeで以下を設定：

- **日本語版**: Build SettingsでPreprocessor Macrosに `ENABLE_JAPANESE=1` を追加
- **英語版**: デフォルト設定のまま

**注意**: macOSでのビルドはXcodeが推奨です。autotoolsはシステムフレームワークとvcpkgライブラリの競合により問題が発生します。

#### 3. autotools（非推奨・Linux開発者向けのみ）

**警告**: macOSでのautotoolsビルドは技術的な問題があります。Xcodeを使用してください。

```bash
# 依存パッケージのインストール（開発用、配布には不要）
brew install autoconf automake libtool autoconf-archive

# ビルドシステム生成
autoreconf -i

# 日本語版
./configure --enable-japanese \
  CPPFLAGS="-I$(pwd)/vcpkg/installed-arm64-osx/arm64-osx/include" \
  LDFLAGS="-L$(pwd)/vcpkg/installed-arm64-osx/arm64-osx/lib" \
  PKG_CONFIG_PATH="$(pwd)/vcpkg/installed-arm64-osx/arm64-osx/lib/pkgconfig"
make

# 英語版（デフォルト）
./configure \
  CPPFLAGS="-I$(pwd)/vcpkg/installed-arm64-osx/arm64-osx/include" \
  LDFLAGS="-L$(pwd)/vcpkg/installed-arm64-osx/arm64-osx/lib" \
  PKG_CONFIG_PATH="$(pwd)/vcpkg/installed-arm64-osx/arm64-osx/lib/pkgconfig"
make
```

### Linux

```bash
cd vcpkg
./install-x64-linux.sh  # 依存関係をビルド

cd ..
autoreconf -ix64-linux/include" \
  LDFLAGS="-L$(pwd)/vcpkg/installed-x64-linux/x64-linux/lib" \
  PKG_CONFIG_PATH="$(pwd)/vcpkg/installed-x64-linux/x64-linux/lib/pkgconfig
  CPPFLAGS="-I$(pwd)/vcpkg/installed-x64-linux/include" \
  LDFLAGS="-L$(pwd)/vcpkg/installed-x64-linux/lib"
make
```

### Windows

Visual Studioプロジェクト（`VisualStudio/AlephOne.sln`）を使用。
vcpkgの依存関係は自動的に統合されます。

---

## ビルド時の切り替え（旧方式・非推奨）

以下はHomebrew依存の方法で、配布時に問題があるため非推奨です。

### 日本語版ビルド

```bash
./autogen.sh
./configure --enable-japanese
make
```

### 英語版ビルド（デフォルト）

```bash
./autogen.sh
./configure
make
```

---

## コード内の条件分岐例

```cpp
#ifdef ENABLE_JAPANESE
    #include "converter.h"
    #include "jp-fonts/DotGothic16-Regular.h"
    #include "jp-fonts/SourceHanMono-Regular.h"
    // 日本語フォントの処理
#endif
```

---

## 技術的な注意点

### 1. Converter層の汎用化

- Shift_JIS専用ではなく、他の言語にも対応可能な設計に
- エンコーディング設定を外部から指定可能に

### 2. フォント埋め込みの条件化

- ビルド時に埋め込み or 外部ファイルを選択可能に
- メモリ使用量への配慮

### 3. UI翻訳の外部化

- 将来的にはハードコードではなく、リソースファイルベースに
- `.po/.mo`形式への移行を検討

### 4. テストの整備

- 日本語環境でのリグレッションテスト
- 文字化けの確認
- フォント表示の確認

### 5. ドキュメント更新

- 日本語対応のビルド方法を英語でドキュメント化
- README更新

---

## 長期的な統合パス

### 理想的な最終形態

- 上流リポジトリに日本語対応がマージされる
- ローカライゼーション機能として統合
- 他言語対応への道を開く

### 現実的なアプローチ

1. まず日本語版を独立したforkとして維持
2. 上流の変更を定期的にマージ
3. 日本語対応部分を上流にPR形式で提案
4. 段階的に統合を進める

---

## タイムライン（想定）

| フェーズ | 作業内容                             | 想定期間   |
| -------- | ------------------------------------ | ---------- |
| Phase 1  | 基盤準備とエンコーディング層の条件化 | 1-2日      |
| Phase 2  | フォント対応の条件化                 | 1-2日      |
| Phase 3  | UI日本語化の条件化                   | 2-3日      |
| Phase 4  | 上流マージとコンフリクト解決         | 3-5日      |
| テスト   | マルチプラットフォームでの動作確認   | 2-3日      |
| **合計** |                                      | **9-15日** |

---

## 次のステップ

1. ✅ 調査完了 - 日本語対応の変更点と上流との差分を特定
2. ⬜ Phase 1の実装開始
3. ⬜ 段階的なマージとテスト
4. ⬜ ドキュメント更新
5. ⬜ 上流へのコントリビューション検討

---

## TODO

### 翻訳

- [ ] 日本語を直書きしている箇所を `JP_TEXT` 化する（現状は英語版でも日本語が表示される）
  - `Source_Files/CSeries/csalerts.mm` - macOS のエラーダイアログ、シナリオ選択パネル
  - `Source_Files/Misc/Statistics.cpp` - 統計情報アップロード中のダイアログ
  - `Source_Files/Network/Metaserver/metaserver_dialogs.cpp` - 更新案内、メタサーバーに登録するゲーム名など
  - `Source_Files/Network/network_dialog_widgets_sdl.cpp` - ゲーム一覧の「（募集中）」表記
- [x] 上流で新しく追加された UI の翻訳（インターフェースサイズ、ゲーム内設定、RETURN TO GAME / QUIT TO DESKTOP など）
- [x] Steam ワークショップのアップロード画面の翻訳（`interface.cpp`）
- [ ] 新しく翻訳した文字列の確認（表示幅のはみ出しを含む）

### ビルド・動作確認

- [ ] ゲームデータを使った日本語表示の確認（ターミナル画面、ダイアログ、HUD）
- [ ] Windows ビルドの確認（`build-windows.ps1`、`VisualStudio/Japanese.props`）
- [ ] 英語版（`ENABLE_JAPANESE` 未定義）のビルド修正 - `FontHandler.cpp` の `next_utf8` が未定義
- [ ] Xcode プロジェクトの macOS デプロイメントターゲット（10.13）を Xcode 26 以降の下限（12.0）に合わせるか検討
  （現状は `build-macos.sh` でコマンドラインから上書き）

---

## 参考情報

- **上流リポジトリ:** https://github.com/Aleph-One-Marathon/alephone
- **日本語版配布:** https://mjolnir.logue.be/
- **プロジェクト管理:** https://github.com/logue/alephone

---

## マージ実施履歴

### 2026年1月25日 - 上流マージ作業完了

#### Phase 1-2: 条件付きコンパイル対応（完了）

**Commit:** `e6c8e0d4`, `13970bef`, `5cc7532c`

1. **converter層の条件化**
   - `Source_Files/CSeries/converter.h/cpp` を `#ifdef ENABLE_JAPANESE` でラップ
   - `configure.ac` に `--enable-japanese` オプション追加
   - `config.h.in` に `ENABLE_JAPANESE` マクロ定義追加

2. **日本語フォントの条件化**
   - `Source_Files/RenderOther/sdl_fonts.cpp` の日本語フォント読み込みを条件化
   - 7つの日本語フォントヘッダー（jp-fonts/*.h）を条件付きコンパイル

3. **ビルドシステム修正**
   - `configure.ac`: AM_ICONV → AC_CHECK_LIB(iconv) に変更（gettext依存を削除）
   - `configure.ac`: AX_CXX_COMPILE_STDCXX([17], [noext], [mandatory]) でC++17サポート
   - `vcpkg.json`: boost-locale, libiconv 依存を追加（静的リンク対応）

#### Phase 3-4: 上流マージとコンフリクト解決（完了）

**Merge Commit:** `3767346f`

1. **マージ実施**
   - ブランチ: `merge-upstream-2026`
   - 上流コミット数: 916 commits ahead
   - コンフリクト数: 約25ファイル

2. **コンフリクト解決方針**
   - マルチバイト処理関連: `--ours` で日本語実装を維持
     - `Source_Files/RenderOther/computer_interface.cpp` - ターミナルテキスト描画
     - `Source_Files/RenderOther/FontHandler.cpp/h` - OpenGLフォントレンダリング
     - `Source_Files/shell.cpp` - setlocale() 初期化（条件付き）
   - UI関連: `--theirs` で上流の英語版を採用
     - `Source_Files/Misc/interface.cpp`
     - `Source_Files/Misc/DefaultStringSets.cpp`
     - その他UIファイル多数

3. **削除された上流機能への対応**
   - `network_sound.h` 削除（Commit: `f9c0d673`）
     - オーディオオーバーネットワーク機能が上流で削除
     - `Source_Files/shell.cpp`, `Source_Files/Network/network_dialogs.cpp` からinclude削除
   - SDL_net削除（Commit: `8fd61d7d`）
     - 上流はasioベースのネットワーキングに移行
     - `Source_Files/shell.cpp` からSDL_net初期化コード削除
   - IMG_savepng.h削除（Commit: `898fdd2d`）
     - IMG_SavePNG関数はSDL2_imageに標準搭載
     - カスタムヘッダー不要に

#### ビルド環境構築

1. **vcpkg依存関係インストール**
   - Triplet: `arm64-osx`
   - 主要パッケージ: SDL2, SDL2-image, SDL2-ttf, OpenAL-soft, Boost 1.88.0, asio, libiconv
   - 静的リンク設定により、Homebrewランタイム依存を回避

2. **Xcodeプロジェクト設定**
   - Bundle Identifier変更推奨: `dev.logue.AlephOneJP`
   - Code Signing: Apple Developer アカウントまたは "Sign to Run Locally"
   - Preprocessor Macros: `ENABLE_JAPANESE=1` を追加必須（Debug/Release両方）
   - Header Search Paths: vcpkg_installed/arm64-osx/include を確認

3. **autotools（非推奨）**
   - macOSではCoreFoundation frameworkの検索順序問題により、autotoolsビルドは非推奨
   - Xcodeビルドを推奨

#### 保存された主要機能

**マルチバイト文字処理（computer_interface.cpp）:**
```cpp
// calculate_line() でsjisChar()を使用
if (sjisChar(text_to_draw[*current_line_start + i])) {
    i++;  // 2バイト文字なら次の1バイトもスキップ
}

// draw_line() でsjis2utf8()を使用
std::string utf8 = sjis2utf8(text_to_draw);
```

**OpenGLフォントレンダリング（FontHandler.cpp）:**
```cpp
// UTF-8マルチバイト文字のイテレーション
const char *start = text;
while (*start) {
    uint32 c;
    start = next_utf8_char(start, &c);
    // 文字ごとの描画処理
}
```

#### 既知の課題

1. **Phase 3未完了**: UI日本語翻訳はスキップ
   - 理由: マージを優先、後で必要に応じて再適用可能
   - 影響: メニュー、ダイアログ、ヘルプが英語表示

2. **ビルドテスト未実施**: Xcodeビルドで最終確認が必要
   - 必須設定: `ENABLE_JAPANESE=1` プリプロセッサマクロ
   - vcpkgインクルードパスの確認

3. **ランタイムテスト未実施**: 日本語テキスト描画の動作確認が必要
   - ターミナル画面での日本語表示
   - フォント読み込み

#### 技術的な変更点まとめ

| 項目 | 変更前 | 変更後 |
|------|--------|--------|
| エンコーディング | 常時有効 | `#ifdef ENABLE_JAPANESE` |
| 日本語フォント | 常時組み込み | `#ifdef ENABLE_JAPANESE` |
| ネットワーク | SDL_net | asio |
| PNG保存 | IMG_savepng.h | SDL_image.h標準 |
| ビルドシステム | autotools | autotools + vcpkg |
| macOSビルド | autotools | **Xcode推奨** |
| 依存管理 | Homebrew | vcpkg（静的リンク） |

### 2026年7月3日 - macOS Xcodeビルド成功

前回（2026年1月）のマージで `--ours` を採用したファイルの一部が2019年ベースのままで、
上流の新APIと不整合を起こしていたため、上流版をベースに日本語対応差分を再適用した。

#### 修正内容

1. **shell.cpp** (Commit: `81e396c9`)
   - 上流版に置き換え（main()はmain.cppに分離済み、initialize_application公開化などに追従）
   - 日本語固有の変更は `setlocale(LC_ALL, "")` のみ再適用（`#ifdef ENABLE_JAPANESE`）

2. **computer_interface.cpp** (Commit: `9f3e5a08`)
   - 上流版に置き換え、JP対応を `#ifdef ENABLE_JAPANESE` で再適用
   - calculate_line: Shift_JIS 1文字単位で送り、TTF_SizeUTF8で計測（スタイル変化対応）
   - draw_line: 描画前に sjis2utf8 変換
   - ワードラップ: 2バイト文字の直後で改行可能（isJChar）
   - calculate_line / count_total_lines / calculate_maximum_lines_for_groups に
     terminal_text_t* 引数を追加

3. **FontHandler** (Commit: `dcc56026`)
   - 上流の lua_hud_objects.cpp が参照する `FontSpecifier::NearFilter` を復活
   - JP版の文字列単位テクスチャキャッシュでフィルタ設定を反映

4. **sdl_fonts.cpp** (Commit: `3b797b03`)
   - 無条件だったJP変更（組み込みフォント、高さ計測、char_width、_text_width、
     _trunc_text、process_macroman）を `#ifdef ENABLE_JAPANESE` で保護
   - 非日本語ビルドは上流の MacRoman 処理・フォントセットに復帰

5. **Xcodeプロジェクト** (Commit: `3a90fb71`)
   - Aleph One JP ターゲットに `ENABLE_JAPANESE=1` を定義
   - converter.cpp をターゲットに追加（`-liconv` は SDL2 が使う）
   - ヘッダー検索パスの再帰グロブ（include/**）を廃止
     （FLACの assert.h がシステムの <assert.h> を隠す問題の修正）
   - include と include/SDL2 のみを明示指定

#### ビルド結果

- **Xcode arm64 Release: ビルド成功**（Aleph One.app 生成、--help 起動確認済み）
- 上流ベースバージョン: Aleph One 1.11 (2025-08-29)

#### 残タスク

- ゲームデータを使った日本語表示の動作確認（ターミナル画面など）
- 英語版（ENABLE_JAPANESE未定義）のビルド確認
- Linux/Windowsビルド確認

---

### 2026年12月12日 - 上流 1.12b1 マージ

上流 master（`728bc217`, Aleph One 1.12b1, 60コミット）をマージ。

#### 主な上流の変更

- `PBProjects/` が `Xcode/` に改名・再構成（#464）。共通コードは静的ライブラリ
  `libalephone` / `libalephonesteam` にまとめられ、各 .app はそれをリンクする
- インターフェーススケール設定、ゲーム内設定、新音楽システムの Lua API、
  ネットゲームの OOS 自動検出、vcpkg ベースライン更新（catch2 追加）など

#### コンフリクト解決

- **Xcodeプロジェクト**: 上流の新プロジェクトを採用し、JP差分を再適用
  - `Xcode/AlephOne.xcodeproj` → `Xcode/AlephOneJP.xcodeproj`、ターゲット/スキーム "Aleph One" → "Aleph One JP"
  - `ENABLE_JAPANESE=1` を全ターゲット（libalephone 含む）の Preprocessor Macros に追加
    （ライブラリとアプリで定義を一致させるため）
  - `converter.cpp/h` を両ライブラリに追加、プロジェクト共通設定に `-lboost_locale` と `include/SDL2` を追加
  - アイコン `Xcode/App_Resources/AlephOne/AlephOneJP.icns`、DEVELOPMENT_TEAM / バンドルID（dev.logue.*）を再適用
- **vcpkg.json**: 上流版を採用し、`boost-locale` と `libiconv` を再追加
- **Marathon1-3 / Steam の Info.plist**: 上流版を採用

### 2026年12月12日 - UI翻訳の復元

2026年1月のマージで上流版に置き換えられ失われていた日本語UI文字列を、旧 `master`（2019年版）から復元。

- 新マクロ `JP_TEXT("English", "日本語")`（`cseries.h`）: ENABLE_JAPANESE 時のみ日本語リテラルに展開。
  英語ビルドは上流と同一の文字列になり、上流マージ時のコンフリクトも行単位で済む
- 旧版の差分（基準: 上流 1.4 `0812dca6` → `master`）から英日ペアを機械抽出し、現行ソースの同一リテラルを置換
  （約590箇所: preferences.cpp, preference_dialogs.cpp, sdl_widgets.cpp, network_dialogs.cpp, shell_options.cpp,
  FileHandler.cpp, csalerts_sdl.cpp, preprocess_map_sdl.cpp, preferences_widgets_sdl.cpp, main.cpp, interface.cpp）
- `DefaultStringSets.cpp`: 日本語テーブルを `DefaultStringSets_ja.h` に分離し `#ifdef ENABLE_JAPANESE` で切替。
  ファイル名テーブル（STR# 129）は上流の値を維持（旧版の Shapes.shpA 等はデータ検出に影響するため）
- About画面の「日本語化」タブ（スタッフ一覧）を復元
- 上流で新たに追加された文字列（Steamアップロード、リモートハブ接続など）は新規翻訳
- `InfoTree.cpp`: JP用の Shift_JIS 変換を `#ifdef ENABLE_JAPANESE` で保護し、
  `put_attr_cstr` が `put()` を呼んでいた不具合（プレイヤー名が属性として保存されない）を `put_attr()` に修正

#### 未翻訳・要確認

- 上流で新規追加されたUI（インターフェースサイズ、ゲーム内設定、RETURN TO GAME 等）は英語のまま
- 旧版にあったが現行コードで削除・変更された文字列（OpenGL詳細設定の一部、マイク設定など）は対象外
- 英語ビルド: FontHandler.cpp の `next_utf8` が未定義でビルド不可（既存の問題、未対応）

### 2026年12月12日 - AlephJPSansMono-Bold の作り直し

- 和文を旧 M+ 2m（2019年）から新しい M+ FONTS の等幅書体 **M PLUS 1 Code Bold** に変更
- 新M+にない文字（全角英数、半角カナ、ギリシャ・キリル、①■★※、矢印、JIS第2水準漢字など）は
  **源ノ等幅 Bold** で補完。Shift_JIS文字リスト 7487文字をすべて収録（旧版は5942文字）
- 欧文（AlephSansMono-Bold を75%縮小）を半角幅の中央に配置（旧版は右にはみ出していた）
- FontForge + Windowsツール（サブセットフォントメーカー、bin2h.exe）の手順を、
  fontTools を使う `data/Japanese_Font/build_fonts.py` に置き換え（`aleph` / `header` コマンド）
- 源ノ等幅（1.002, 2019）と DotGothic16（1.001）は新版がないため変更なし

### 2026年12月12日 - ビルドスクリプトの整備

`mxe-build.sh`（MXEによるWindowsクロスビルド）を廃止し、ルートに各プラットフォーム用のスクリプトを追加。

- `build-macos.sh` - vcpkg で依存関係を入れ、Xcode で "Aleph One JP" をビルド → `dist/macos/<arch>/`（動作確認済み）
- `build-linux.sh` + `Dockerfile.linux` - Ubuntu 24.04 コンテナ内で `--enable-japanese` ビルド → `dist/linux/`
  （`--native` でホスト上でもビルド可。動作確認済み、arm64 Docker で `--help` の日本語表示を確認）
- `build-windows.ps1` - MSBuild + vcpkg マニフェストでビルド（**Windows 実機では未確認**）

関連する修正:

- `configure.ac`: glibc では iconv が libc に含まれるため `--enable-japanese` が iconv 未検出で失敗していたのを修正
- Visual Studio: `VisualStudio/Japanese.props`（`ENABLE_JAPANESE=1`、`/utf-8`）を各プロジェクトで読み込み、
  `converter.cpp/h` を LibAlephOne に追加
- `vcpkg.json`: `libiconv` を Windows でも導入
- `converter.cpp`: `iconv()` の入力引数が `char**` / `const char**` のどちらでもコンパイルできるようにした

---

_最終更新: 2026年12月12日_
