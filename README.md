# Petal Sketch — ランダマイズ・サンプラー VST3

複数のWAVファイルを読み込み、MIDIノートごとにプールからランダムに
選んだサンプルを重ねて再生するサンプラーです。Dowfi「Vine」のような
操作感（Mutate / Bloom / Spread / Color / Tail / Sprout）を目指し、
グレイン要素はありません。同じMIDIパターンでも毎回違う組み合わせに
なり、キー／スケール量子化で調性は崩れません。
GUIは淡いピンク／ブルー／ミントのパステルカラーに丸みのあるノブと
ピル型ボタンで、泡と雲の背景画像（`Assets/background.jpg`）に合わせた
kawaiiデザインです。JUCE製、VST3 + Standalone対応。

## 機能

- **サンプルプール**: 「Add WAV...」ボタン、またはウィンドウへの
  ドラッグ＆ドロップで複数ファイルを追加できます
  （WAV / AIFF / FLAC / MP3 / OGG）。「Clear」でプールを空にできます。
  プロジェクト保存時にファイルパスも保存され、次回開いたときに自動で
  再読み込みされます。
- **組み合わせランダマイズ**: MIDIノート1つにつき `Bloom` の数だけ
  ボイスが鳴り、各ボイスがプールからランダムに（プールが十分大きければ
  重複なしで）サンプルを選びます。開始位置（Mutate）、パン（Spread）、
  ピッチのランダム幅、逆再生の確率もノートごとに変わります。
- **キー量子化**: 指定したキーとスケール（メジャー、マイナー、メジャー／
  マイナーペンタトニック、ドリアン、リディアン、ミクソリディアン、
  ハーモニックマイナー）に各ボイスのピッチを自動で合わせます。
  - `Key`: 合わせたいキー
  - `Sample Root`: 元ファイルのルート音（例: Cのピアノ素材ならC）。
    ここが合っていないと量子化の基準がずれます。
  - `Quantise to Key`: オフにすると自由なピッチになります。
- **MIDI演奏**: ノートを押すと、その音程（中央のC基準で移調）で
  サンプルが再生されます。GUI下部の鍵盤でも演奏できます。
  `Loop` オンで押している間ループし、離すと `Tail` の時間で
  フェードアウト＋リバーブの余韻が残ります。オフ（ワンショット）では
  サンプル末尾まで再生し、離すとTailで減衰します。
- **Sprout**: オンにすると、ノートごとにColor（サチュレーション）と
  リバーブ量、ステレオの広がりがランダムに切り替わります。
- **Keep Pitch**: オンにすると移調・ランダムピッチを無効化し、元の
  ピッチのまま再生します。
- **プリセット**: `Soft Layers`（3層の柔らかい重なり）、
  `Chop`（Mutate強めの短いチョップ）、`Dream Pad`
  （4層ループ＋長いTail）。

## パラメータ

| パラメータ | 説明 |
|---|---|
| Mutate | 開始位置のランダム幅（0で常に先頭から） |
| Bloom | 1ノートあたりのレイヤー数（1〜4）。各レイヤーが別サンプルを選ぶ |
| Spread | ステレオ位置のランダム幅 |
| Color | ソフトサチュレーション量 |
| Attack | ボイスの立ち上がり時間 |
| Tail | 離した後の減衰時間。長いほどリバーブも深くなる |
| Pitch / Pitch Random | 基本ピッチ（半音）とランダム幅 |
| Reverse | ボイスが逆再生になる確率 |
| Gain | 出力ゲイン |

デフォルトは Bloom 2 + Mutate 0.35 + ペンタトニック量子化です。
複数のワンショットやループをまとめて読み込むほど、組み合わせの
バリエーションが増えます。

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
- `build\PetalSketch_artefacts\Release\VST3\Petal Sketch.vst3`
- `build\PetalSketch_artefacts\Release\Standalone\Petal Sketch.exe`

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
   git commit -m "Petal Sketch v0.1"
   git remote add origin https://github.com/<ユーザー名>/<リポジトリ名>.git
   git push -u origin main
   ```

3. pushすると自動でビルドが始まる。GitHubのリポジトリの
   **Actions** タブ → 「Build Windows VST3」で進行状況を確認できる。
   手動で再実行したいときは同タブの **Run workflow** からも実行可能。
4. 完了したら、その実行ページ下部の **Artifacts** から
   `PetalSketch-Windows` をダウンロードして展開する。中身は
   `VST3/Petal Sketch.vst3` と `Standalone/Petal Sketch.exe`。
5. `Petal Sketch.vst3`（フォルダごと）を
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
│   ├── PluginProcessor.h/.cpp サンプラーエンジン＋キー量子化
│   └── PluginEditor.h/.cpp    GUI（波形表示、再生開始位置ドット）
├── build-windows.bat
├── build-linux.sh
└── .github/workflows/build-windows.yml
```

## 既知の制限（v0.2）

- 背景画像は2000×2000pxの高解像度版を使用し、GUIはリサイズ可能で
  HiDPI表示でも綺麗に表示されます。
- サンプルファイル自体はプロジェクトに埋め込まれません（パスのみ保存）。
  ファイルを移動すると再読み込みが必要になります。
- ピッチ検出はしないため、`Sample Root` は手動設定です。
