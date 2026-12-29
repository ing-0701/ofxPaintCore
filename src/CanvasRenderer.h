#pragma once

#include "PaintEngine.h"

#include <functional>

namespace paintcore {

// レイヤーを重ねる順序と表示対象の選択を、個別のレイヤーを描く処理から分離する。
class CanvasRenderer {
public:
	// const Layer & と ofFbo & を引数とするコールバック関数を保持する型
	// このコールバック関数の内容は各レイヤーの描画処理
	// ペイントソフトに応じた描画方式をペイントソフト側で指定できる
	using DrawLayer = std::function<void(const Layer &, ofFbo &)>;

	// previewLayerIdだけプレビューに差し替え、残りの表示レイヤーは確定画像を順番にコールバックへ渡す。
	static void draw(
		PaintEngine & engine,
		int previewLayerId,
		const DrawLayer & drawLayer = drawNormalLayer);

	// デフォルト描画方式
	static void drawNormalLayer(const Layer & layer, ofFbo & source);
	// FBOを、指定された不透明度で上書き合成
	static void drawNormalImage(ofFbo & source, float opacity = 1.0f);
};

}
