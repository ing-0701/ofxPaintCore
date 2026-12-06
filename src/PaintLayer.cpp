#include "PaintLayer.h"

namespace paintcore {

// レイヤーは確保直後に透明で初期化する。未初期化のテクスチャ内容が合成されるのを防ぐ。
Layer::Layer(
	int layerId,
	const std::string & layerName,
	const PaintSettings & settings)
	: id(layerId)
	, name(layerName) {
	canvas.allocate(settings.makeFboSettings());

	canvas.begin();
	ofClear(0, 0, 0, 0);
	canvas.end();
}

// 幅と高さだけを指定する便利用。その他の設定はPaintSettingsの既定値を使う。
Layer::Layer(
	int layerId,
	const std::string & layerName,
	int width,
	int height)
	: Layer(layerId, layerName, PaintSettings { width, height }) {
}

}
