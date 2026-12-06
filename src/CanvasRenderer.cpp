#include "CanvasRenderer.h"

namespace paintcore {

void CanvasRenderer::draw(
	PaintEngine & engine,
	int previewLayerId,
	const DrawLayer & drawLayer) {

	const auto & layers = engine.getLayers();

	// 配列の後ろから描き、一覧の上のレイヤーほど手前に表示する
	for (auto it = layers.rbegin(); it != layers.rend(); ++it) {
		const Layer & layer = **it;

		if (!layer.visible) {
			continue;
		}

		ofFbo & source = (layer.id == previewLayerId)
			? engine.getStrokePreview()
			: (*it)->canvas;

		drawLayer(layer, source);
	}
}

void CanvasRenderer::drawNormalLayer(const Layer & layer, ofFbo & source) {
	drawNormalImage(source, layer.opacity);
}

void CanvasRenderer::drawNormalImage(ofFbo & source, float opacity) {
	if (opacity <= 0.0f) {
		return;
	}

	ofEnableAlphaBlending();
	ofSetColor(ofFloatColor(opacity, opacity, opacity, opacity));

	glBlendEquation(GL_FUNC_ADD);
	glBlendFuncSeparate(
		GL_ONE, GL_ONE_MINUS_SRC_ALPHA,
		GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

	source.draw(0, 0);
}

}
