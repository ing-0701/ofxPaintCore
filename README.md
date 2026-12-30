# ofxPaintCore

![標準UIの実行画面](./images/default-ui.png)

openFrameworksでペイントソフトを作るためのアドオンです。  <br>
自作ペイントソフトの開発と、イラストを入力とする研究用アプリケーションの開発において、共通する描画処理やUIを再利用するために開発しました。

`PaintEditor` のオブジェクトを作成し、openFrameworksの各イベント関数から対応するメソッドを呼び出すだけで、ブラシ・レイヤー・Undo/Redoなどの基本機能を備えたペイントソフトを作成できます。

描画機能とUIを分離しているため、標準UIの配置を変えたり、独自のUIから描画機能だけを使ったりできます。ブラシの形状やレイヤーごとの描画処理も変更できます。

## 基本的な使い方

1. 本リポジトリをopenFrameworksの `addons/ofxPaintCore` に配置します。
2. Project Generatorで `ofxPaintCore` と `ofxGui` を追加してプロジェクトを生成します。
3. `ofApp` に `PaintEditor` のオブジェクトを作成し、各イベント関数から対応するメソッドを呼び出します。

具体的な実装については、[サンプルプロジェクト](./example-basic)をご覧ください。

**動作確認環境**

- Windows 11
- openFrameworks v0.12.1
- Visual Studio 2022

## 標準UI

| 機能 | 操作 |
| --- | --- |
| ペン・消しゴム | Pen のオン／オフで切り替え、太さと不透明度をそれぞれ調整 |
| 色 | カラーピッカーで描画色を選択。Background で背景色を変更 |
| レイヤー | 追加・削除・選択、ドラッグでの並べ替え、表示切り替え、不透明度の調整 |
| クリア | 選択中のレイヤーの描画内容を消去 |
| Undo / Redo | ボタンまたは `Ctrl+Z` / `Ctrl+Shift+Z` |

履歴に残るのは、ストローク、クリア、レイヤーの追加・削除です。並べ替えや不透明度の変更は標準では履歴に残りません。

## レイアウトの変更

`PaintEditorLayout` の各メンバ変数を設定し、`PaintEditor` の `setup()` に引数として渡すことで、標準UIのレイアウトを変更できます。

**変更できる項目**
- カラーピッカー・ブラシパネル・背景色変更ボタン・レイヤーパネルの配置
- 各ボタン・スライダー・カラーピッカーのサイズ
- レイヤー一覧の表示行数と各行のサイズ
- レイヤーパネル全体の表示・非表示

**変更できない項目**
- 各パネル内の部品の並び順や個別の配置
- 各部品の個別の表示・非表示
- キャンバス自体の配置
- 初期化後のレイアウト変更

以下は、ブラシスライダーの高さを変更し、レイヤー一覧の表示行数を10行に増やし、背景色変更ボタンをレイヤーパネルの下に配置する例です。

```cpp
paintcoreui::PaintEditorLayout layout;

// 各UIの左上の座標を指定
layout.colorPickerPosition = { 808, 20 };
layout.brushPanelPosition = { 808, 324 };
layout.layerAreaPosition = { 1080, 20 };

// ペンの太さ・不透明度スライダーのサイズを変更
layout.penSizeSliderSize = { 256, 40 };
layout.penAlphaSliderSize = { 256, 40 };

// レイヤー一覧の表示行数と各行のサイズを変更
layout.visibleLayerRows = 10;
layout.layerRowSize = { 256, 32 };

// 背景色変更ボタンをレイヤーパネルの16px下に配置
layout.backgroundButtonPosition = {
    layout.layerAreaPosition.x,
    layout.layerAreaBottom() + 16
};

editor.setup(layout);
```

![標準UIの実行画面](./images/custom-layout.png)

## 初期設定の変更

`PaintSettings` の各メンバ変数を設定し、`PaintEditor` のコンストラクタに引数として渡すことで、キャンバスや履歴に関する初期設定を変更できます。

**変更できる項目**

| 設定項目 | 初期値 | 内容 |
|---|---|---|
| `width` | `800` | キャンバスの横幅（px） |
| `height` | `600` | キャンバスの縦幅（px） |
| `initialBackground` | `ofColor::white` | キャンバスの初期背景色 |
| `internalFormat` | `GL_RGBA32F` | キャンバスや履歴画像の内部フォーマット |
| `historyCapacity` | `20` | 保持する履歴の最大件数 |
| `strokeChunkSize` | `10` | ストロークの途中保存の基準となるスタンプ数 |

指定しなかった項目には初期値が使用されます。

以下は、キャンバスサイズを1024×768px、背景色を黒、履歴の最大件数を30件に変更する例です。

```cpp
// ofApp.h のクラス内に記述
static paintcore::PaintSettings makePaintSettings() {
    paintcore::PaintSettings settings;
    settings.width = 1024;
    settings.height = 768;
    settings.initialBackground = ofColor::black;
    settings.historyCapacity = 30;
    return settings;
}

paintcoreui::PaintEditor editor{makePaintSettings()};
```

**注意事項**

- キャンバスの幅・高さ・履歴の最大件数には1以上の整数を指定してください。
- キャンバスの解像度や履歴の最大件数を増やすと、GPUメモリの使用量も増加します。
- 標準UIはキャンバスの右端を基準に自動配置されます。キャンバスサイズを変更する場合は、UIが収まるようにウィンドウサイズも調整してください。<br>独自のレイアウトを指定する場合は、キャンバスとの重なりにも注意してください。
- `strokeChunkSize` は、描画中のストロークを何個のスタンプごとに途中保存するかを指定します。<br>値が大きすぎるとプレビュー更新時の再描画量が増え、小さすぎると画像のコピーが頻繁に発生するため、いずれも描画負荷が増加する可能性があります。
- ストロークの途中保存の頻度にかかわらず、1ストロークにつき履歴は1件です。

## ブラシの差し替え

ブラシは線に沿って小さな図形や画像を繰り返し描画します。この1回分の描画をスタンプと呼びます。

図形や任意の画像を使って、スタンプの描画処理を独自に実装することができます。

- `setImageStamp()`：指定した画像をスタンプとして使用します。
- `setStamp()`：中心座標と半径を受け取る描画関数を指定します。
- `setDetailedStamp()`：上記に加え、回転角度・ストロークID・スタンプ番号を利用した描画処理を指定できます。

## 独自のUIを使う

標準UIが不要な場合は、描画と履歴を管理する [PaintSession](./src/PaintSession.h) を直接使えます。`PaintEditor` を使う場合も、`editor.paint` から同じ機能にアクセスできます。

| 操作 | 主なメソッド |
| --- | --- |
| 初期化・表示 | `setup()` / `draw()` |
| 描画開始・継続・確定 | `pointerPressed(p)` / `pointerDragged(p)` / `pointerReleased()` |
| ブラシの設定 | `setBrushSettings(settings)` |
| レイヤー操作 | `addLayer()` / `selectLayer(id)` / `moveLayer(id, index)` / `deleteLayer(id)` |
| 履歴操作 | `undo()` / `redo()` |

`p` にはキャンバス左上を原点とする座標を `glm::vec2` で渡します。

## 独自機能の追加

### レイヤーごとに描画処理を変える

[`LayerExtension`](./src/LayerExtension.h) を継承することで、独自の描画処理を持つレイヤーを作ることができます。`draw(ofFbo& source, float time)` をオーバーライドします。<br>`source` には確定済みの画像か、描画中のストロークを含むプレビューが渡されます。

独自の描画処理を追加したレイヤーでも、表示・非表示の切り替え、不透明度の調整、
並べ替え、削除とそのUndo/Redoなど、標準のレイヤー管理機能をそのまま利用できます。

例えば、[サンプルプロジェクトのofApp.h](./example-basic/src/ofApp.h) で、
以下のクラスを `BasicPaintApp` の前に定義すると、元画像を変えずにレイヤーの表示位置を左右に動かせます。

```cpp
#include <cmath>

class SwayLayer : public paintcore::LayerExtension {
public:
    void draw(ofFbo& source, float time) override {
        ofPushMatrix();
        ofTranslate(10.0f * std::sin(time), 0.0f);
        paintcore::LayerExtension::draw(source, time);
        ofPopMatrix();
    }
};
```

`editor.setup();` の後で、この効果を持つレイヤーを追加します。

```cpp
editor.paint.addLayer(std::make_unique<SwayLayer>());
```

中間画像の確保には `setup()`、元画像の変更を検知してキャッシュを無効にするには `markDirty()` を利用できます。

### 独自の操作をUndo/Redoに対応させる

[`paintcore::HistoryAction<paintcore::PaintSession>`](./src/HistoryAction.h) を継承し、操作前後の状態を保持するクラスを作ります。`undo()` と `redo()` に状態を戻す処理と再適用する処理を実装し、操作が成功した後に履歴オブジェクト（`std::unique_ptr`）を  `editor.paint.recordAction(std::move(action))` で登録します。

### 活用例

[GlowingDrawing](https://github.com/ing-0701/GlowingDrawingForWEB) では、通常のレイヤーに加えて、描いた線が時間とともに明滅する発光レイヤーを実装しています。発光処理は [GlowFilter.cpp](https://github.com/ing-0701/GlowingDrawingForWEB/blob/main/src/GlowFilter.cpp) で確認できます。
