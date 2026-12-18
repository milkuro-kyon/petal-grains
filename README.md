# Petal Grains — グラニュラーサンプラー VST3

WAVファイルを読み込み、MIDIノートで演奏するランダマイズ・グラニュラー
サンプラーです。Dowfi「Vine」の方向性（サンプルプールから毎回ランダムに
選ぶ、Mutate / Bloom / Spread / Tail / Sprout的な操作感、ミニマルなGUI）を
参考にしつつ、phritzのような有機的で浮遊感のあるフレーズ（スケールを
ゆっくり歩くグレインの重なり）とキー／スケール量子化を中心に据えています。
GUIは淡いピンク／ブルー／ミントのパステルカラーに丸みのあるノブと
ピル型ボタンで、泡と雲の背景画像に合わせたkawaiiデザインです。
JUCE製、VST3 + Standalone対応。GUI背景は泡と雲の淡いブルーの画像
（`Assets/background.jpg`）です。

## 機能

- **サンプルプール**: 「Add WAV...」ボタン、またはウィンドウへのドラッグ＆ドロップで
  複数ファイルを追加できます（WAV / AIFF / FLAC / MP3 / OGG）。
  グレインごとにプールからランダムに1つ選ばれるので、同じMIDIでも毎回違う
  テクスチャになります。「Clear」でプールを空にできます。
  プロジェクト保存時にファイルパスも保存され、次回開いたときに自動で
  再読み込みされます。
- **ランダマイズ**: グレインの位置・ピッチ・長さ・パンをランダム化。
  それぞれランダムの幅をパラメータで調整できます。逆再生の確率も設定可能。
- **キー量子化**: 指定したキーとスケール（メジャー、マイナー、メジャー／
  マイナーペンタトニック、ドリアン、リディアン、ミクソリディアン、
  ハーモニックマイナー）にグレインのピッチを自動で合わせます。
  ランダムピッチでも調性が崩れません。
  - `Key`: 合わせたいキー
  - `Sample Root`: 元ファイルのルート音（例: Cのピアノ素材ならC）。
    ここが合っていないと量子化の基準がずれます。
  - `Quantise to Key`: オフにすると自由なピッチになります。
- **MIDI演奏**: MIDIノートを押している間、その音程（中央のC基準で移調、
  キー／スケール量子化も適用）でグレインが再生されます。GUI下部の鍵盤でも
  演奏できます。ノートを離した後は `Tail` の時間だけ余韻が続きます。
  `Drone` をオンにするとMIDIなしで常時再生します。
- **Sprout**: オンにすると、ノートごとにリバーブ量とステレオの広がりが
  ランダムに切り替わります。
- **Auto Phrase**: スケールの音をランダムウォーク（主に順次進行、時々
  オクターブ跳躍）しながらグレインを重ね、浮遊感のあるフレーズを
  自動生成します。MIDI演奏に重ねても、Drone単体でも使えます。
- **プリセット**: `Petal Phrase`（phritz寄り: 疎らで長いグレイン＋長い余韻）、
  `Cloud Pad`（密な雲）、`Chop`（短いチョップ）。
- **Color**: ソフトサチュレーションで温かみを足します。
- **Keep Pitch**: オンにすると移調・ランダムピッチを無効化し、元のピッチの
  まま再生します（VineのKEEP相当）。
- **リバーブ**: 内蔵リバーブ（Mix / Size）。

## パラメータ

| パラメータ | 説明 |
|---|---|
| Bloom (Density) | 1秒あたりのグレイン数（0.5〜80） |
| Grain Size | グレインの長さ（10〜2000ms） |
| Position / Mutate | 再生位置の中心とランダム幅（開始位置のずらし） |
| Pitch / Pitch Random | 基本ピッチ（半音）とランダム幅 |
| Size Random | グレイン長のランダム幅（最大で2倍／半分） |
| Spread | ステレオ位置のランダム幅 |
| Reverse | グレインが逆再生になる確率 |
| Attack / Tail | 雲の立ち上がりと、ノートを離した後の余韻の長さ |
| Color | ソフトサチュレーション量 |
| Gain | 出力ゲイン |
| Reverb Mix / Size | リバーブ量と広さ |

デフォルトはBotanica寄りの設定です（ペンタトニック量子化 + Auto Phrase +
Bloom 8 + Grain Size 380ms + Mutate 0.5 + Tail 2.5s + Reverb 0.45）。

## ビルド方法

必要なもの: CMake 3.22以上、C++17コンパイラ。JUCE 8.0.4 は CMake が
自動で取得します（初回のみネット接続が必要）。

### Windows（VST3）

Visual Studio 2022（C++デスクトップ開発ワークロード）と CMake を入れて:

```bat
build-windows.bat
```

または手動で:

```bat
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

生成物:
- `build\PetalGrains_artefacts\Release\VST3\Petal Grains.vst3`
- `build\PetalGrains_artefacts\Release\Standalone\Petal Grains.exe`

`.vst3` を `C:\Program Files\Common Files\VST3\` にコピーすると
Ableton Live などのDAWで使えます。

#### GitHub Actionsで自動ビルド（手元にビルド環境がなくてもOK）

このフォルダ（`granular-sampler/`）自体をリポジトリのルートにして
GitHubにpushすると、`.github/workflows/build-windows.yml` が
Windows（windows-2022 + Visual Studio 2022）でReleaseビルドし、
VST3とStandaloneを成果物（Artifact）としてアップロードします。
`.github` がリポジトリの最上位に来ることが条件です
（親フォルダごとpushして `.github` が下の階層にあると動きません）。

手順:

1. GitHubで空のリポジトリを作成する（README等は追加しない）。
2. このフォルダで以下を実行する（URLは自分のリポジトリに置き換え）:

   ```sh
   cd granular-sampler
   git init -b main
   git add .
   git commit -m "Petal Grains v0.1"
   git remote add origin https://github.com/<ユーザー名>/<リポジトリ名>.git
   git push -u origin main
   ```

3. pushすると自動でビルドが始まる。GitHubのリポジトリの
   **Actions** タブ → 「Build Windows VST3」で進行状況を確認できる。
   手動で再実行したいときは同タブの **Run workflow** からも実行可能。
4. 完了したら、その実行ページ下部の **Artifacts** から
   `PetalGrains-Windows` をダウンロードして展開する。中身は
   `VST3/Petal Grains.vst3` と `Standalone/Petal Grains.exe`。
5. `Petal Grains.vst3`（フォルダごと）を
   `C:\Program Files\Common Files\VST3\` にコピーし、DAWで
   プラグインを再スキャンすると使えるようになる。

以降はコードを変更してpushするたびに自動で再ビルドされます。
ビルドが失敗した場合はActionsのログで、Configure／Build／
Verify artefacts のどのステップで止まったかを確認してください。

### Linux（検証用）

```sh
./build-linux.sh
```

依存: `libx11-dev libxext-dev libxinerama-dev libxrandr-dev libxcursor-dev
libfreetype6-dev libasound2-dev libcurl4-openssl-dev` など。

### macOS

```sh
cmake -B build -G Xcode
cmake --build build --config Release
```

## 構成

```
granular-sampler/
├── CMakeLists.txt
├── Assets/background.jpg      GUI背景画像（バイナリ埋め込み）
├── Source/
│   ├── PluginProcessor.h/.cpp グラニュラーエンジン＋キー量子化
│   └── PluginEditor.h/.cpp    GUI（波形表示、グレイン位置ドット）
├── build-windows.bat
├── build-linux.sh
└── .github/workflows/build-windows.yml
```

## 既知の制限（v0.1）

- 背景画像は250×250pxのため、拡大表示では少し柔らかく見えます。
  高解像度版に差し替えればそのまま綺麗になります
  （`Assets/background.jpg` を置き換えて再ビルド）。
- サンプルファイル自体はプロジェクトに埋め込まれません（パスのみ保存）。
  ファイルを移動すると再読み込みが必要になります。
- ピッチ検出はしないため、`Sample Root` は手動設定です。
