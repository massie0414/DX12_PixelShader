# DirectX 12 で学ぶピクセルシェーダー

1 枚の三角形と、11,520 枚の三角形で作った三葉結びを、同じ [ピクセルシェーダー](shaders/PixelShader.hlsl) で描く C++ / HLSL のサンプルです。表示を切り替えると、頂点属性の補間、テクスチャの参照、光源による色の変化を順に確認できます。

![テクスチャと照明を適用した三葉結びの実行画面](docs/knot.png)

## ビルドと起動

Windows 11 x64、Visual Studio 2026、MSVC v145、Windows SDK 10.0.26100.0 で動作を確認しました。

1. Visual Studio Installer で「C++ によるデスクトップ開発」を選び、MSVC v145 の x64/x86 ビルドツールと Windows SDK をインストールします。
2. [PixelShader.sln](PixelShader.sln) を Visual Studio 2026 で開きます。
3. プラットフォームを **x64**、構成を **Debug** または **Release** にして、**F5** でビルド・実行します。

コマンドラインを使う場合は、Visual Studio 2026 の Developer PowerShell でリポジトリのルートに移動し、次を実行します。

```powershell
msbuild .\PixelShader.sln /m /p:Configuration=Release /p:Platform=x64
.\x64\Release\PixelShader.exe
```

HLSL はビルド時に `FxCompile` で Shader Model 5.1 にコンパイルし、生成したバイトコードを実行ファイルに組み込みます。512 × 512 の縞模様のテクスチャは起動時に生成するため、画像素材のダウンロードや外部パッケージの導入は不要です。

## 最初に試すこと

起動時は、照明を当てた三葉結びがゆっくり回転します。**T** で三角形に切り替え、**1 → 2 → 3** の順に押してください。

| 1　頂点色 | 2　テクスチャ | 3　テクスチャと照明 |
| --- | --- | --- |
| ![赤・緑・青の補間](docs/color.png) | ![補間した UV で参照した模様](docs/texture.png) | ![法線と光源を使った陰影](docs/lighting.png) |
| 頂点から離れるにつれて色が混ざります。 | 補間した UV 座標に応じて縞模様が現れます。 | 左ドラッグで光源を動かすと、模様の上をハイライトが移動します。 |

三角形は平面ですが、3 頂点に異なる向きの法線を設定しています。モード 3 で光源を動かすと、輪郭が同じまま曲面のように見える効果を確認できます。

| 操作 | 動作 |
| --- | --- |
| `1` / `2` / `3` | 頂点色 / テクスチャ / テクスチャと照明 |
| `T` | 三角形と三葉結びの切り替え |
| `W` | 各三角形の辺を重ねて表示・非表示 |
| マウスの左ドラッグ | 光源の X・Y 座標を変更。モード 3 で効果を確認できます |
| `Space` | 三葉結びの回転を一時停止・再開 |
| `R` | 形状・表示・回転・光源を初期状態に戻す |
| `Esc` | 終了 |

## 頂点からピクセルの色が決まるまで

1. [Scene.cpp](src/Scene.cpp) が位置、法線、UV 座標、色、光の遮られにくさを表す `visibility` を頂点ごとに用意します。[Renderer.cpp](src/Renderer.cpp) が頂点とテクスチャを GPU に転送し、描画時に変換行列と光源位置などを渡します。
2. [VertexShader.hlsl](shaders/VertexShader.hlsl) が頂点をクリップ空間に変換し、ワールド座標、法線、UV、色などを [PixelInput](shaders/Common.hlsli) に出力します。
3. ラスタライザーが三角形の内側で各属性を補間します。例えば今回の三角形は各頂点の奥行きが同じなので、重心では赤・緑・青の寄与がそれぞれ 1/3 になります。リニア RGB の 1/3 を sRGB に変換すると、8 ビットで各チャンネルは約 156 です。
4. [PixelShader.hlsl](shaders/PixelShader.hlsl) の `main` が補間された値を受け取ります。モード 2 では `surface.Sample(linearWrap, input.uv)` でテクスチャを読み、モード 3 ではさらに `shade` で照明を計算します。最後に `SV_TARGET` へ色を出力します。

照明計算では、補間で長さが変わった法線を正規化します。法線と光源方向の内積で拡散反射を、法線とハーフベクトルの内積で鏡面反射を求めます。

```hlsl
float3 N = normalize(input.normal);
float3 L = normalize(lightPosition - input.worldPosition);
float3 V = normalize(cameraPosition - input.worldPosition);
float3 H = normalize(L + V);

float diffuse = saturate(dot(N, L));
float highlight = pow(saturate(dot(N, H)), 64.0) * diffuse;
```

これに環境光と輪郭光を加えます。三葉結びでは、近くの部分が光を遮る度合いを CPU であらかじめ近似し、補間された `visibility` で交差部分を暗くしています。`W` の辺表示には、各辺上で対応する成分が 0 になる重心座標を使います。

## 描画の確認とテスト

通常は既定の Direct3D 12 デバイスを使い、作成できない場合はソフトウェアレンダラーの WARP に切り替えます。明示的に WARP を使うには、起動時に `--warp` を指定します。

```powershell
.\x64\Release\PixelShader.exe --warp
```

`--capture` を付けると、ウィンドウを表示せずに 5 枚の PNG を作業ディレクトリの `captures\` に保存して終了します。同名の画像は上書きします。

```powershell
Start-Process .\x64\Release\PixelShader.exe -ArgumentList '--capture' -Wait
```

ビルド済みの構成に対して [CheckRendering.ps1](tests/CheckRendering.ps1) を実行すると、WARP で描画した画像から頂点色、重心の補間色、テクスチャ、照明、辺の表示を検証できます。Debug では利用可能な場合に Direct3D 12 デバッグレイヤーも有効にし、画像出力時に警告やエラーを検出するとテストが失敗します。

```powershell
.\tests\CheckRendering.ps1 -Configuration Debug
.\tests\CheckRendering.ps1 -Configuration Release
```
