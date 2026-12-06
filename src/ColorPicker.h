#pragma once

#include "ofMain.h"
#include "ofxGui.h"

namespace paintcoreui {
// 色相をスライダーで選び、色の矩形上で彩度・明度を指定する。表示寸法と色画像の内部解像度を分けている。
class ColorPicker {
public:
	// 色の矩形とHueの表示寸法を個別に指定する。displaySizeを使うオーバーロードでは正方形を作る。
	void setup(float x, float y, glm::vec2 pickerSize, glm::vec2 hueSize);
	void setup(float x, float y, float displaySize = 256.0f);
	void drawPicker();
	void drawHueSlider();

	// 画面座標から色を選ぶ
	// 枠の外では最寄りの端に丸める
	void pick(float x, float y);

	ofColor getColor() const;
	// Hueスライダーの入力登録を切り替える。描画するかどうかは呼び出し側が決める。
	void setEnabled(bool enabled);
    void setColor(const ofColor& color);
    void select(float x, float y);
    void drawSelection() const;
    bool contains(float x, float y) const { return pickerRect.inside(x, y); }
	// 色選択部分とHueスライダーを含む領域。
	ofRectangle bounds() const {
		return pickerRect.getUnion(hue.getShape());
	}
    void update();

private:
	static constexpr int SIZE = 256;

	// 0〜1の色相。pixelsは色の表を作るCPU画像、textureはその表を表示するGPU画像。
	ofxFloatSlider hue;
	ofPixels pixels;
	ofTexture texture;
	ofRectangle pickerRect;

	// 色画像を最後に更新したときの色相。選択座標はウィンドウ座標ではなく色画像上の座標で保持する。
	float lastHue = -1.0f;
	ofColor pickedColor = ofColor::black;
    glm::vec2 selection { 0, 255 };

	void updateTexture();
	ofColor colorAt(int x, int y);

};
}
