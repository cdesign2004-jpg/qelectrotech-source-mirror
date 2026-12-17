# Claude への指示（cdesign2004-jpg のフォーク専用）

**【最優先事項】返信は必ず日本語で行うこと（作業の報告・まとめ・質問も含む。コードやコミットメッセージ以外は日本語）。**

## このリポジトリ
- QElectroTech 0.100 のフォーク。開発ブランチは `dev/0.100`（タグ `0.100` が起点、本家は `qelectrotech/qelectrotech-source-mirror`）。
- 開発環境・exe 化のスクリプトは別リポジトリ `cdesign2004-jpg/qet-dev-setup`。
- `dev/0.100` に push すると GitHub Actions（`.github/workflows/windows-dist.yml`）が Windows 版をビルドし、zip を pre-release `dev-latest` に置く。ユーザーはそれを `D:\Share\QElectroTech\dist` に展開して使う。

## 作業の決まり
- 変更は 1 つの論理的な単位ごとにコミットし、メッセージ（英語）に理由を書く。末尾に Co-Authored-By と Claude-Session の行を付ける。
- 既存の動作を変える機能は、設定で切り替えられるようにする（ユーザーの指示がある場合はそれに従う）。
- 図面の編集は QUndoCommand を通して「元に戻す」で戻せるようにする。
- 画面の文字列は英語で tr() に書き、日本語訳を `lang/qet_ja.ts` に手で追加する（ビルドで .ts を書き換えない。`QET_UPDATE_TS` は OFF）。
- インデントはタブ、1 行 80 文字以内、新しいメンバー変数は `m_` で始める。
- クラウドで Release ビルドし、Xvfb 上でユーザーの図面のコピーを使って動作を確かめてから push する。
- ユーザーへの報告は、使い方・確かめたこと・注意点を日本語で簡潔に。
