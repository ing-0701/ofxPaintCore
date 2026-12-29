#include "PaintLayer.h"

namespace paintcore {

// レイヤーは確保直後に透明で初期化する。未初期化のテクスチャ内容が合成されるのを防ぐ。
Layer::Layer(
	int layerId,
	const std::string & layerName,
	const PaintSettings & paintSettings)
	: id(layerId)
	, name(layerName) {
	canvas.allocate(paintSettings.makeFboSettings());

	canvas.begin();
	ofClear(0, 0, 0, 0);
	canvas.end();
}
}
