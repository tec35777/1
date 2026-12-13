凪 / NAGI  ·  UE 5.5  一人称の海中散歩

UE 5.9 用の簡易起動手順
UE と Visual Studio を閉じ、展開先の Build59.cmd を実行します。UE 5.9 でビルドし、成功時にエディタを開きます。
この方法では .uproject の既定の関連付け（5.5）は変更しません。次回も同じ cmd で開けます。
Play で海が生成されます。ビルド失敗時は %LOCALAPPDATA%\UnrealBuildTool\Log.txt を確認してください。

UE 5.5 用の手順
Windows では Unreal Engine 5.5 と Visual Studio 2022 の「C++ によるゲーム開発」、Windows SDK を用意してください。
ZIP を展開し、Nagi.uproject を右クリックして Generate Visual Studio project files を実行します。
Nagi.sln を開き Development Editor / Win64 で Nagi をビルドします。
Nagi.uproject を開いて Play → New Editor Window (PIE) を選び、画面をクリックします。
起動時の Entry マップは空です。Play で海と生き物と音が生成されます。

WASD で歩く / マウスまたは矢印で見回す / Space で浮上
泳いでいる間は W で視線の方向へ進みます。C または左 Ctrl で下降。砂底に戻ると歩行に切り替わります。
左 Shift で加速 / M で消音切替 / R で開始地点 / Esc で PIE 終了

約 58 × 34 m の遊泳範囲です。岩の当たり判定は簡易式です。
水面は光の模様を動かす簡易表現です。水上には出られません。
Source/Nagi/Reef.cpp で景観、魚、操作、合成音を調整できます。
UE5 でのコンパイルと実機動作は未確認です。

調整版 02
UE 5.9 では新しいフォルダに展開して Build59.cmd を起動します。
初回は UE 同梱の Python Editor Script Plugin と Editor Scripting Utilities を使い、
Content/Python/init_unreal.py が /Game/Nagi/M_ReefTint を生成します。
シェーダーの準備が終わってから Play を押してください。外部 Python のインストールは不要です。
色が出ない場合は出力ログで LogPython と M_ReefTint を検索してください。
魚に約 2.85 m まで近づき、次に後ろへ下がって遊泳ルートへの復帰を確認できます。

調整版 03
別フォルダへ展開し Build59.cmd で起動します。初回のシェーダー準備後に Play。
砂地と岩の動く光、上を向いたときの水面、斜めから見た半透明の光の筋、
静止時に漂う微粒子を確認できます。光の筋は加算合成による近似です。
指向性ライトを太陽1つに統一しました。
効果が出ない場合は Content/Nagi に M_Sand03、M_Rock03、M_Water03、
M_Rays03 があるか確認し、出力ログの LogPython と LogShaderCompilers を確認してください。
