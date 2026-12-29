#pragma once

#include "Brush.h"
#include "ofxGui.h"

namespace paintcoreui {

// 太さ・不透明度のスライダーの管理
class BrushControls {
public:
	ofxFloatSlider penSize;
	ofxFloatSlider penAlpha;
	ofxFloatSlider eraserSize;
	ofxFloatSlider eraserAlpha;

	// ブラシの初期設定でセットアップ
	// 内部の0〜255のアルファはUIで0〜1として扱う
	void setup(
		float x,
		float y,
		float width = 256.0f,
		float height = 30.0f,
		const paintcore::BrushSettings & initial = {},
		float minimumSize = 0.05f,
		float maximumSize = 1.0f,
		float minimumAlpha = 0.01f,
		float maximumAlpha = 1.0f) {
		setupSlider(
			penSize, "penSize",
			initial.size, minimumSize, maximumSize,
			x, y, width, height);

		setupSlider(
			penAlpha, "penAlpha",
			initial.color.a / 255.0f,
			minimumAlpha, maximumAlpha,
			x, y + 32.0f, width, height);

		setupSlider(
			eraserSize, "eraserSize",
			initial.eraserSize, minimumSize, maximumSize,
			x, y, width, height);

		setupSlider(
			eraserAlpha, "eraserAlpha",
			initial.eraserAlpha / 255.0f,
			minimumAlpha, maximumAlpha,
			x, y + 32.0f, width, height);
	}

	// モードに対応する2項目だけを描画
	// 標準のPaintEditorでは表示する部品をBrushパネルに登録
	void draw(bool isPen) {
		if (isPen) {
			penSize.draw();
			penAlpha.draw();
		} else {
			eraserSize.draw();
			eraserAlpha.draw();
		}
	}

	// スライダーの値をBrushSettingsに反映する
	void applyTo(paintcore::BrushSettings & brushSettings) {
		brushSettings.size = static_cast<float>(penSize);
		brushSettings.eraserSize = static_cast<float>(eraserSize);

		brushSettings.color.a = static_cast<unsigned char>(
			static_cast<float>(penAlpha) * 255.0f);
		brushSettings.eraserAlpha = static_cast<float>(eraserAlpha) * 255.0f;
	}

private:
	// 初期値を設定範囲へ収めてから、表示時の位置とサイズを設定
	void setupSlider(
		ofxFloatSlider & slider,
		const std::string & name,
		float initial,
		float minimum,
		float maximum,
		float x,
		float y,
		float width,
		float height) {
		slider.setup(
			name,
			ofClamp(initial, minimum, maximum),
			minimum,
			maximum);

		slider.setSize(width, height);
		slider.setPosition(x, y);
	}
};

}
