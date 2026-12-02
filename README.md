# Retro Verb QR ― デジタル・ルームシミュレーター・リバーブ

JUCE 8 で作った、初期のルームシミュレーション型デジタルリバーブ（Quantec QRS タイプ）を目指したエフェクトプラグインです。Retro Verb シリーズの1つです。

## このプラグインについて

- **名前**: Retro Verb QR（メーカー名: keiso、プラグインコード: RVQR）
- **形式**: VST3 と AU（Audio Unit）の両方をビルドします（＋ Standalone）
- **対応チャンネル**: モノラル入力／ステレオ入力対応、出力はステレオ
- **動作環境**: macOS 10.13（High Sierra）以降（Intel Mac）／ macOS 11（Big Sur）以降（Apple Silicon Mac）。ユニバーサルバイナリです。最低バージョンはビルド設定で 10.13 に固定しています（`CMAKE_OSX_DEPLOYMENT_TARGET=10.13`）

## 特徴

看板は「実在しそうな部屋の再現」と Freeze です。

- **モジュレーションなし**: 尾が揺れないので、ピアノやボーカルのピッチに色が付きません。コーラスで揺れる Retro Verb 224 とは正反対の設計です
- **Room Size が主役**: 部屋の体積（30〜30,000 m³）を変えると、初期反射の間隔と尾の長さが連動して変わります
- **Freeze**: 尾を無限に保持できます。ON でリバーブへの入力が閉じて尾が保たれ、OFF で通常の減衰に戻ります

## 商標について

本プラグインは、クラシックな Quantec QRS ルームシミュレーターに着想を得た**独自の作品**です。Quantec と提携・公認の関係はなく、Quantec の製品でもありません。製品名・画面には「Quantec」「QRS」を使わず、「QRS タイプ」などの表現は音の傾向を説明するための記述的な表現です。

## パラメーター

全パラメーターとも DAW からオートメーションできます。

| パラメーター | 範囲 | 初期値 | 説明 |
|---|---|---|---|
| Program | Room / Small Room / Hall / Space | Room | タンクの調整（尾の長さ倍率・初期反射の量）が切り替わります |
| Room Size | 30〜30,000 m³（対数） | 1,000 m³ | 部屋の体積。初期反射の間隔と尾の長さに連動します |
| Decay | 0.3〜20.0 秒（対数） | 2.0 秒 | メインコントロール。Freeze 中は無効です |
| Pre-Delay | 0〜250 ms | 10 ms | リバーブが始まるまでの遅れ |
| Bass Decay | 0.5〜2.0 倍 | 1.0 倍 | 低域だけの残響時間の倍率 |
| Damping | 2〜16 kHz | 9 kHz | 尾の高域の減衰の速さ（暗さ） |
| Density | 0〜100 % | 85 % | 拡散の強さ。低いと反射が粒立ちます |
| Low Cut | 20〜500 Hz | 60 Hz | 入力側のローカット |
| High Cut | 4〜20 kHz | 15 kHz | ウェット側のハイカット |
| Width | 0〜100 % | 100 % | 残響のステレオ幅 |
| Mix | 0〜100 % | 100 % | ドライ／ウェットのバランス。センドで使う想定の初期値です |
| Output | -24〜+12 dB | 0 dB | 最終音量 |
| Freeze | ON / OFF | OFF | 尾を無限に保持します |
| ON/OFF | ON / OFF | ON | 切り替えは約40msのクロスフェードで、バイパス中もリバーブ回路は回り続けます |
| Preset | 下表の5種 | Init | 選んだときにだけ Program を含む各パラメーターへ反映されます |

## プリセット（Preset）

| Preset | 変更される値 | 想定 |
|---|---|---|
| Init | Program=Room、全パラメーターを初期値にリセット（Freeze も OFF） |  |
| Natural Vocal | Program=Room / Room Size 500 m³ / Decay 1.4 秒 | 自然なボーカルの部屋感 |
| Piano Room | Program=Room / Room Size 2,000 m³ / Decay 2.8 秒 / Density 90 % | ピアノの部屋鳴り |
| Large Hall | Program=Hall / Decay 6.0 秒 / Bass Decay 1.3 倍 | 大きなホール |
| Frozen Space | Program=Space / Decay 12.0 秒 | Freeze は自動では入りません。使うときに手動で ON にしてください |

- Preset を選んだ後は各ノブは自由に動かせます。別の Preset に切り替えたときにだけ値が再設定されます。
- プロジェクトを読み込んだときに、保存されていたノブ位置がプリセットで上書きされることはありません。

## ライセンス（Licence）

Copyright (C) 2026 keiso

本プロジェクトは **GNU Affero General Public License v3.0（AGPL-3.0）** の下で公開されています。全文はリポジトリ直下の `LICENSE` ファイルをご覧ください。

- 本プロジェクトは JUCE 8 を使用しており、その利用形態は JUCE の AGPLv3 オープンソースライセンスです。
- 本プラグインに対応するソースコード（Corresponding Source）は、このリポジトリそのものです。

## ビルドの仕組み

このプロジェクトを GitHub に置くと、`.github/workflows/build-mac.yml` により GitHub の Mac（macos-15-intel ランナー、ユニバーサルバイナリ）が自動でビルドします。JUCE 本体はビルド時に自動でダウンロードされます。ワークフローには、ビルド後に `vtool` で最低 macOS バージョン（minos）を Intel／Apple Silicon 別に確認し、読めなかった場合（空欄・解析不能）も含めて上限（Intel 10.13／Apple Silicon 11.0）を超えたら失敗させるステップが含まれています。

## 手順

### 1. Actions でビルドを実行する

- ファイルをアップロード（main ブランチへの push）すると自動でビルドが始まります
- 手動実行は、リポジトリの **Actions** タブ →「Build macOS plugin」→「Run workflow」
- 緑色のチェックマークが付けば成功です

### 2. 成果物をダウンロードする

1. Actions タブで完了した実行（run）を開きます
2. ページ下部の **Artifacts** から `RetroVerbQR-macOS` をダウンロードします（要GitHubログイン）
3. zip を展開すると、中に次の2つが入っています
   - `Retro Verb QR.vst3`
   - `Retro Verb QR.component`

### 3. Mac にインストールする

| ファイル | コピー先 |
|---|---|
| `Retro Verb QR.vst3` | `~/Library/Audio/Plug-Ins/VST3/` |
| `Retro Verb QR.component` | `~/Library/Audio/Plug-Ins/Components/` |

すでに古い版が入っている場合は、先に古い版を削除してからコピーしてください。

### 4. 隔離属性を外す（未署名ビルドのため必要）

ターミナルで次の2行を実行してください。

```sh
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/\"Retro Verb QR.vst3\"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/\"Retro Verb QR.component\"
```

### 5. DAW で確認する

1. Studio One などの DAW を起動します（起動時にスキャンされます）。すでに起動していた場合はプラグインの再スキャンを実行してください
2. エフェクト一覧に **Retro Verb QR**（keiso 製）が表示されれば成功です
3. Room Size と Decay の効き、Freeze の保持と解除、尾に揺れ（ピッチの色付き）がないか、ON/OFF でプチノイズが出ないかを確認してください

## プロジェクト構成

```
.
├── CMakeLists.txt            ビルド設定（JUCE 8.0.10 を自動取得、最低macOS 10.13）
├── LICENSE                   AGPL-3.0 全文
├── SPEC.md                   確定仕様書 v1.0
├── Source/
│   ├── QrReverb.h              リバーブ本体（DSP：無変調タンク＋初期反射＋Freeze）
│   ├── PluginProcessor.h/.cpp  パラメーター／プリセット／入出力処理
│   └── PluginEditor.h/.cpp     画面（ロータリー11個＋Program/Presetコンボ＋Freeze/ON＋バージョン表示）
├── Test/
│   └── TestMain.cpp            DSPサニティテスト（任意ビルド、製品には含まれません）
└── .github/workflows/
    └── build-mac.yml         GitHub Actions の自動ビルド設定（minos確認ステップ付き）
```

## 修正履歴

### v1.0.0（2026-12-03）初版
