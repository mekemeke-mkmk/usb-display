# usb-display

USB での有線 LAN 接続を使って、タブレットやノート PC を軽量な拡張ディスプレイとして扱うためのプロジェクトです。

このリポジトリは、有線ネットワーク上で低遅延の拡張表示とタッチ入力返送を検証するプロジェクトです。Surface Pro 6のUEFI xDCI/FFUは調査済みですが、通常OSで維持できる公開されたdevice-mode経路ではないため、実用経路には使用しません。

## コンセプト

- 規格準拠のGigabit Ethernetを優先
- 有線前提で低遅延を重視
- 既存の GPU 映像出力やドックに依存しない
- 将来的には OS から仮想ディスプレイとして認識させる
- Windows 先行、将来はマルチ OS 対応

## 現在の実用方針

- メインPC内蔵1GbE → Cat5e以上 → Surface側USB 3.x Gigabit Ethernet
- 既存の拡張表示・タッチ経路として [spacedesk](https://www.spacedesk.net/) を評価
- 独自コードは共通フレーム処理、タッチ型、UDP測定・再構成を担当

既存のJPEG/TCP MVPとUDP実験は用途を分けて共存します。spacedeskは同梱せず、公式配布物を案内するだけです。

## ディレクトリ構成

- `docs/` 要件、アーキテクチャ、ロードマップ
- `proto/` フレームプロトコル定義
- `src/common/` 送受信で共有する型・設定・テレメトリ
- `src/common/` 内の再利用可能なdatagram/frame共通処理
- `apps/windows-sender/` Windows 送信側の実装方針
- `apps/windows-receiver/` Windows 受信側の実装方針
- `scripts/` 環境確認スクリプト
- `tools/` 依存の少ない補助ツール
- `versions/` 編集バージョンをフォルダ名で管理

## すぐ使うコマンド

```sh
./scripts/check-env.sh
node ./tools/print-plan.mjs
node ./tools/validate-docs.mjs
./scripts/test-smoke.sh
```

`cmake` がある環境では次も実行できます。

```sh
cmake -S . -B build
cmake --build build
```

## 現在の優先順位

1. Windows 向け MVP の実装言語を決める
2. 固定領域キャプチャを作る
3. JPEG 圧縮 + TCP 送信を作る
4. 受信側デコードと描画を作る
5. 遅延と帯域を測る

## 編集バージョン運用

- 現在の編集バージョンは [EDIT_VERSION](EDIT_VERSION) で管理します。
- 各編集バッチごとに `versions/` 以下へ記録します。

## Surface Pro 6研究の結論

調査要約は [docs/surface-pro6-research.md](docs/surface-pro6-research.md) にあります。FFUはMicrosoft署名済みsalt-bound PKCS#7要求を必要とするブート時WinUSBフラッシュ機能で、通常Windows/Linuxの表示用USB gadgetではありません。原本、PE、dump、逆アセンブルはこの公開リポジトリに含めません。

## 開発

```sh
./scripts/test-smoke.sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

詳細な選定理由と停止境界は [docs/wired-display-architecture.md](docs/wired-display-architecture.md) を参照してください。
