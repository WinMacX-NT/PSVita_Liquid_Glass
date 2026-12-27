# Vita Liquid Glass

PlayStation Vita向けのネイティブホームブリューアプリです。  
AppleのLiquid Glassおよび [bilalgursen/liquid-glass](https://github.com/bilalgursen/liquid-glass) の光学シェーダー設計を参考に、**vitaGL + GLSL** でリアルタイムの屈折・凸レンズ拡大・ぼかし・色収差・反射・弾力スプリングアニメーションを960×544で実装しました。

> **LiveArea画像について**  
> 元のソースZIPに含まれる `sce_sys/livearea/contents/bg.png` と `startup.png` は、このリポジトリには未追加です。そのため、現在のVPKにはカスタムLiveArea背景・起動画面は含まれません。アプリ本体のソースとシェーダーは含まれています。


---

## 重要な前提条件（実機）

本アプリは `vitaGL` のランタイムシェーダーコンパイラ（`vitaShaRK` / `SceShaccCg`）を使用しているため、PS Vita実機（およびVita3K）では **`libshacccg.suprx`** が必要です。

> 本パッケージにはソニーの著作物である `libshacccg.suprx` は**含まれていません**。ご自身のPS Vita実機から抽出・配置してください。

- **配置場所**：`ur0:data/libshacccg.suprx`
- **抽出ガイド**：[Vita Troubleshooting Guide - Extract libshacccg.suprx](https://samilops2.gitbook.io/vita-troubleshooting-guide/shader-compiler/extract-libshacccg.suprx)

---

## ダウンロード

インストール用の `VitaLiquidGlass.vpk` は [GitHub Releases](https://github.com/WinMacX-NT/PSVita_Liquid_Glass/releases) からダウンロードしてください。  
リリースにVPKが添付されていない場合は、まだビルド済み配布ファイルが公開されていません。

---

## インストール方法

1. PS Vitaに HENkaku / Ensō および VitaShell を導入済みであることを確認します。
2. `ur0:data/libshacccg.suprx` が配置されていることを確認します。
3. `VitaLiquidGlass.vpk` を `ux0:` に転送し、VitaShellでインストールします。
4. LiveAreaに追加された **Vita Liquid Glass**（TITLE ID: `VLGL00001`）を起動します。

---

## 主な機能

- **メイン画面（Home）**
  - リアルタイム光学屈折するHeroガラスカードとインタラクティブな追従ガラスオーブ
  - 描画方式・品質・FPSのリアルタイム表示
  - Demo Gallery / Settings / Exit への切り替え
- **デモ画面（Demo Gallery）** — `[L/R]` または上部タブのタッチで切り替え
  - **A. Glass Button**：Clear / Tinted Accent / Warm Coral の3種類。押すと弾力的に膨らみ、離すとスプリングで復帰。内部プレスグロウ付き。
  - **B. Glass Card & Draggable Lens**：フロストガラスカード＋ドラッグして背景文字の上を動かせる凸レンズガラスカード。
  - **C. Glass Tabs**：切り替え時に伸縮するリキッドガラスインジケーター（メインタブ & サブタブ）。
  - **D. Glass Slider**：操作中につまみが変形し、リアルタイムに屈折強度・色収差強度を変更。
  - **E. Glass Switch**：ON/OFF切り替え時に弾力的に移動・変形するトグルスイッチ。
  - **F. Glass Menu**：項目選択で滑らかに追従するリキッドガラスハイライト。
  - **G. Glass Dialog**：背景を暗くし、スプリングバウンスで開閉する中央モーダルガラスダイアログ。
- **設定画面（Settings）**
  - 描画品質（LOW / MEDIUM / HIGH）— FBO解像度とブラータップ数を動的に調整
  - FPS制限（30 / 60）
  - 屈折強度（Refraction）
  - ぼかし強度（Blur）
  - 反射強度（Reflection）
  - 色収差強度（Chromatic Aberration）
  - アニメーション速度（Animation Speed）
  - 背景テーマ（Aurora Mist / Ocean Prism / Sunset Silk / Emerald Garden / Midnight Neon）
  - デバッグHUD表示 / 背面タッチ光源制御
  - 設定は `ux0:data/VitaLiquidGlass/settings.cfg` に自動保存されます。

---

## 操作方法

| 入力 | 動作 |
| --- | --- |
| 左スティック | ガラスカーソル移動（光源方向も追従） |
| 十字キー | 項目フォーカス移動 / スライダー・設定値の調整 |
| ○ボタン | 決定 / ボタン押下 / トグル |
| ×ボタン | 戻る / ダイアログを閉じる / ホームへ戻る |
| L / R トリガー | デモタブ切り替え |
| START | 設定 / メニューへショートカット |
| SELECT | FPS・デバッグ情報オーバーレイの表示切り替え |
| 前面タッチパネル | 直接タップ・ドラッグ操作（ボタン・レンズ・スライダー・タブ） |
| 背面タッチパネル | ガラス縁のハイライト光源方向を傾斜操作（設定でON/OFF可） |

---

## ビルド方法

VitaSDK および `vitaGL`・`vitaShaRK`・`SceShaccCgExt`・`libmathneon`・`taihen` がインストールされた環境で実行します。

```bash
export VITASDK=/usr/local/vitasdk
export PATH=$VITASDK/bin:$PATH
vdpm install libmathneon vitaShaRK SceShaccCgExt taihen vitaGL

cmake -S . -B build
cmake --build build -j4
```

出力：`build/VitaLiquidGlass.vpk`

---

## 動作確認ステータス（v1.03）

- **クロスコンパイル・リンク・SELF・VPK生成**：成功（`-Wall -Wextra` エラー0・警告0）
- **VPK内部構造確認**：`sce_sys/param.sfo` (`APP_VER=01.03`), `eboot.bin`, 8-bitインデックスPNG `sce_sys/icon0.png` & LiveArea画像・XMLすべて整合性確認済み
- **実機動作報告（v1.02まで）**：PS Vita実機にてインストール・起動・描画動作を確認済み（オーバークロック時 8〜20 FPS）
- **v1.03最適化ビルドの実機計測**：未計測（上書きインストールしてデバッグHUDの `FPS (ms)` で比較してください）

### v1.03 主な最適化内容

- 背景＋背景文字を単一FBOパスに統合（毎フレーム2回のシーン切替と960×544の余分なブリット1回を削除）
- 1/4解像度の5タップ・バイリニア・ガウシアン事前ブラーFBO導入（25タップ相当の滑らかなフロストを1テクスチャリード化）
- `LiquidGlass` シェーダーを `Clear` / `Frost` に分割し、解析的SDF勾配（`roundRect` 8回→1回）および `pow()` ゼロ化（5回→0回）・フラグメント内除算ゼロ化
- 品質別FBO調整：LOW `384×218 (RGB565)` / MEDIUM `480×272 (RGB565)` / HIGH `720×408 (RGBA8)`（16-bit帯域半減＋簡易ディザ）
- ガラス先行描画によるシェーダー切替削減（Settings: 26回→2回）、非対称シャドウマージン、`GL_TRIANGLE_STRIP` + 静的VBO、フォント＋白矩形アトラス統合（1バッチ描画）
- `vglSetupRuntimeShaderCompiler(SHARK_OPT_FAST, TRUE, TRUE, TRUE)` による `fastprecision` 有効化

---

## 本プロジェクトのライセンス

このリポジトリのオリジナルコードは、MIT Licenseで公開しています。詳細はルートの `LICENSE` を参照してください。  
第三者ライブラリや参考プロジェクトのライセンスは個別に適用されます。必ず `LICENSES/` 内のライセンスと `THIRD_PARTY_NOTICES.txt` を確認してください。

---

## 使用オープンソースライブラリ & ライセンス

詳細は同梱の `LICENSES/` ディレクトリを参照してください。

- **VitaSDK** (`vitasdk/vdpm`)
- **vitaGL** (`Rinnegatamante/vitaGL`) — LGPL-3.0
- **vitaShaRK / SceShaccCgExt / libmathneon / taiHEN**
- **Liquid Glass UI** (`bilalgursen/liquid-glass`, シェーダー設計参考) — MIT License
---

## 開発者・開発ツール

- **Developer / Maintainer:** [WinMacX-NT](https://github.com/WinMacX-NT)
- **AI-assisted development tool:** [Google Antigravity](https://antigravity.google/)

本プロジェクトは Google Antigravity を開発支援ツールとして使用して制作しました。設計・実装・ビルド手順の作成やコードの編集にAI支援を活用しています。
