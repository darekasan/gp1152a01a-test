# gp1152a01a-test

DAM-G70から取り出したVFDを点灯するテスト

ハードはArduinoで、パソコン側はC#/Windowsのプログラムで画像を転送して表示します。

## ファイル説明

- gp1152a01a-test.ino
  - Arduino NanoやUno(ATmega328P)用に最適化したテスト用プログラム
  - 電源投入後、全点灯・消灯・四辺点灯を順番に行います
  - 結線方法はコメントで書いてあります
- gp1152a01a-test-stable.ino.bak
  - Arduinoの標準関数のみを使った移植しやすいテスト用プログラム
  - 機能はgp1152a01a-test.inoと一緒
  - Raspberry Pi Picoでの動作実績あり
- VFDsender.cs
  - マイコンボードにシリアルで画像を転送するテスト用プログラム
  - `C:\Windows\Microsoft.NET\Framework\v4.0.30319\csc.exe`とか使ってコンパイルしてください
  - コマンドラインで使います
    - オプションを何も指定せず実行すると説明が出ます
    - `VFDsender.exe -i .\test_240x36.png -p COM5 -b`みたいな感じで使います

9割くらいChatGPTに書いてもらいましたが実機で動作確認済みです。なお、モジュールには高い電圧を生成する箇所があるので、電源を入れている間はむやみに触らず、高圧部に他の線や端子などが触れないよう注意してください。