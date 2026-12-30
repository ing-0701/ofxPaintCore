#pragma once

#include "ofMain.h"
#include "ofxGui.h"

namespace paintcoreui {
class ColorPicker {
public:
	// カラーピッカー本体・色相スライダーのサイズ設定と設置
	// 変数の初期値再設定
	void setup(float x, float y, glm::vec2 pickerSize, glm::vec2 hueSize);

	void drawPicker();
	void drawHueSlider();

	void pick(float x, float y);

	// 色と該当する選択位置を更新
	// 枠の外では最寄りの端に丸める
	void select(float x, float y);
	// 選択位置を示す円の描画を更新
	void drawSelection() const;

	ofColor getColor() const;
	// 外部からの色更新
	void setColor(const ofColor & color);

	// カラーピッカーを非表示にした時に誤反応しないように登録のオンオフを切り替えられるようにする
	void setEnabled(bool enabled);

	// マウスがピッカー内にあるかの判定
	bool contains(float x, float y) const { return pickerRect.inside(x, y); }

	// 色選択部分とHueスライダーを含む領域の取得
	ofRectangle bounds() const {
		return pickerRect.getUnion(hue.getShape());
	}

	// 色相が変わったときだけ見た目を更新
    void update();

private:
	static constexpr int SIZE = 256;

	// hueは0～1
	ofxFloatSlider hue;
	ofPixels pixels;
	ofTexture texture;
	ofRectangle pickerRect;

	// 色画像を最後に更新したときの色
	// 最新の色相と違った場合更新処理
	// 起動してすぐ更新するように初期値-1.0f
	float lastHue = -1.0f;
	// 選択中の色
	ofColor pickedColor = ofColor::black;
	// カラーピッカー上で現在選択されている位置
	// ウィンドウ座標ではなくカラーピッカー座標(256×256)
    glm::vec2 selection { 0, 255 };

	// カラーピッカー座標を入れると色が取得できる関数
	// 下へ進むほど明度が下がるよう上下の向きを反転する
	ofColor colorAt(int x, int y);

	// 色相が変わったときだけピッカーの画像を更新
	void updateTexture();
};
}
