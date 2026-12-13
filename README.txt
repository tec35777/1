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
