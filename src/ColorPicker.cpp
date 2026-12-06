#include "ColorPicker.h"
#include <algorithm>

namespace paintcoreui {

// 以前からの指定方法を、正方形の色領域と高さ30pxのHueへ変換する。
void ColorPicker::setup(float x, float y, float displaySize) {
	setup(x, y, { displaySize, displaySize }, { displaySize, 30.0f });
}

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

	lastHue = -1.0f;
	pickedColor = ofColor::black;
	selection = { 0.0f, SIZE - 1.0f };

	updateTexture();
}

// 内部画像では横方向が彩度、縦方向が明度。下へ進むほど明度が下がるよう上下の向きを反転する。
ofColor ColorPicker::colorAt(int x, int y) {
	ofColor color;
	color.setHsb(
		static_cast<float>(hue) * 255.0f,
		x,
		255 - y);
	return color;
}

// 色相が変わったときだけ色の表を作り直し、GPUへ転送する。選択位置の変更だけでは表自体は変化しない。
void ColorPicker::updateTexture() {
	const float currentHue = hue;

	if (currentHue == lastHue) {
		return;
	}

	for (int y = 0; y < SIZE; y++) {
		for (int x = 0; x < SIZE; x++) {
			pixels.setColor(x, y, colorAt(x, y));
		}
	}

	texture.loadData(pixels);
	lastHue = currentHue;
}

// 固定解像度の色画像を、指定された画面上の矩形へ拡大縮小して描く。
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

void ColorPicker::select(float x, float y) {
	// 画面上の位置を、256×256の色画像内の位置へ変換する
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

void ColorPicker::pick(float x, float y) {
    select(x, y);
    drawSelection();
}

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

void ColorPicker::setEnabled(bool enabled) {
	if (enabled) {
		hue.registerMouseEvents();
	} else {
		hue.unregisterMouseEvents();
	}
}

// 選択色を外部から設定するときは、Hueと選択マーカーもRGBから求め直す。
void ColorPicker::setColor(const ofColor& color) {
    pickedColor = color;
    hue = color.getHue() / 255.0f;
    selection = {color.getSaturation(), 255.0f - color.getBrightness()};
    updateTexture();
}
// 同じ彩度・明度の位置に留まったまま、Hueの変更だけで選択色を更新する。
void ColorPicker::update() {
    if (static_cast<float>(hue) != lastHue) {
        updateTexture();
        pickedColor = colorAt(static_cast<int>(selection.x), static_cast<int>(selection.y));
    }
}

}
