#include "ColorPicker.h"
#include <algorithm>

namespace paintcoreui {

// カラーピッカー本体・色相スライダーのサイズ設定と設置
// 変数の初期値再設定
void ColorPicker::setup(
	float x, float y, glm::vec2 pickerSize, glm::vec2 hueSize) {

	pickerRect.set(x, y,
		std::max(1.0f, pickerSize.x), std::max(1.0f, pickerSize.y));

	hue.setup("Hue", 0.0f, 0.0f, 1.0f,
		std::max(1.0f, hueSize.x), std::max(1.0f, hueSize.y));
	hue.setPosition(x, pickerRect.getBottom() + 2.0f);

	// 色の画像の解像度は、表示サイズに関係なく256×256
	pixels.allocate(SIZE, SIZE, OF_PIXELS_RGBA);
	texture.allocate(pixels);

	// 起動してすぐ更新するように初期値-1.0f
	lastHue = -1.0f;
	pickedColor = ofColor::black;
	selection = { 0.0f, SIZE - 1.0f };

	updateTexture();
}

// カラーピッカー座標を入れると色が取得できる関数
// 下へ進むほど明度が下がるよう上下の向きを反転する
ofColor ColorPicker::colorAt(int x, int y) {
	ofColor color;
	color.setHsb(
		static_cast<float>(hue) * 255.0f,
		x,
		255 - y);
	return color;
}

// 色相が変わったときだけピッカーの画像を更新
void ColorPicker::updateTexture() {
	if (hue == lastHue) {
		return;
	}

	for (int y = 0; y < SIZE; y++) {
		for (int x = 0; x < SIZE; x++) {
			pixels.setColor(x, y, colorAt(x, y));
		}
	}

	texture.loadData(pixels);
	lastHue = hue;
}

void ColorPicker::drawPicker() {
	updateTexture();

	ofPushStyle();
	ofSetColor(255);
	texture.draw(
		pickerRect.x,
		pickerRect.y,
		pickerRect.width,
		pickerRect.height);
	ofPopStyle();
}

void ColorPicker::drawHueSlider() {
	hue.draw();
}

void ColorPicker::pick(float x, float y) {
	select(x, y);
	drawSelection();
}

// 色と該当する選択位置を更新
// 枠の外では最寄りの端に丸める
void ColorPicker::select(float x, float y) {
	// ウィンドウ座標を、カラーピッカー座標(256×256)へ変換
	const float textureX = (x - pickerRect.x) * SIZE / pickerRect.width;
	const float textureY = (y - pickerRect.y) * SIZE / pickerRect.height;

	const int localX = static_cast<int>(
		ofClamp(textureX, 0.0f, SIZE - 1.0f));

	const int localY = static_cast<int>(
		ofClamp(textureY, 0.0f, SIZE - 1.0f));

	pickedColor = colorAt(localX, localY);

	selection = {
		static_cast<float>(localX),
		static_cast<float>(localY)
	};
}

// 選択位置を示す円の描画を更新
void ColorPicker::drawSelection() const {
	// 色画像内の位置を、画面上の位置へ戻す
	const float localX = selection.x * pickerRect.width / SIZE;

	const float localY = selection.y * pickerRect.height / SIZE;

	// 選択位置に、現在の色を示す円を表示する
	ofPushStyle();

	ofFill();
	ofSetColor(pickedColor);
	ofDrawCircle(
		pickerRect.x + localX,
		pickerRect.y + localY,
		10);

	ofNoFill();
	ofSetColor(150);
	ofSetLineWidth(2);
	ofDrawCircle(
		pickerRect.x + localX,
		pickerRect.y + localY,
		10);

	ofPopStyle();
}

ofColor ColorPicker::getColor() const {
	return pickedColor;
}

// 外部からの色更委
void ColorPicker::setColor(const ofColor& color) {
    pickedColor = color;
    hue = color.getHue() / 255.0f;
    selection = {color.getSaturation(), 255.0f - color.getBrightness()};
    updateTexture();
}

// カラーピッカーを非表示にした時に誤反応しないように登録のオンオフを切り替えられるようにする
void ColorPicker::setEnabled(bool enabled) {
	if (enabled) {
		hue.registerMouseEvents();
	} else {
		hue.unregisterMouseEvents();
	}
}

// 色相が変わったときだけ見た目を更新
void ColorPicker::update() {
    if (static_cast<float>(hue) != lastHue) {
        updateTexture();
        pickedColor = colorAt(static_cast<int>(selection.x), static_cast<int>(selection.y));
    }
}

}
