#pragma once

#include "PaintEngine.h"

#include <functional>

namespace paintcore {

// レイヤーを重ねる順序と表示対象の選択を、個別のレイヤーを描く処理から分離する。
class CanvasRenderer {
public:
	// 返り値がvoid、引数がLayer&, ofFbo&の任意の関数
	// ↑このコメントは誤りです
	// コールバックはconst Layer&とofFbo&を受け取る。描画に使うFBOと、読み取り専用のレイヤー情報を渡す。
	// ペイントソフトに応じた描画方式をペイントソフト側で指定できる
	// あくまで描画方式だけで、描画の手順はpaintcoreによって決められている
	using DrawLayer = std::function<void(const Layer &, ofFbo &)>;

	// previewLayerIdだけプレビューに差し替え、残りの表示レイヤーは確定画像を順番にコールバックへ渡す。
	static void draw(
		PaintEngine & engine,
		int previewLayerId,
		const DrawLayer & drawLayer = drawNormalLayer);

	// ペイントソフト側で描画方式を指定しなかった場合のデフォルト描画方式
	static void drawNormalLayer(const Layer & layer, ofFbo & source);
	// アルファ乗算済みの色を持つFBOを、指定されたレイヤー不透明度で上書き合成する。
	static void drawNormalImage(ofFbo & source, float opacity = 1.0f);
};

}
