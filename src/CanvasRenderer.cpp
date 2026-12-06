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

		// 非表示レイヤーは合成の呼び出し自体を省く。画像や履歴は保持される。
		if (!layer.visible) {
			continue;
		}

		// ストローク中だけ、そのレイヤーの確定画像を最新のプレビューで置き換えて表示する。
		ofFbo & source = (layer.id == previewLayerId)
			? engine.getStrokePreview()
			: (*it)->canvas;

		drawLayer(layer, source);
	}
}

// 独自の描画コールバックがない場合の処理。レイヤーに保存されている表示不透明度を使う。
void CanvasRenderer::drawNormalLayer(const Layer & layer, ofFbo & source) {
	drawNormalImage(source, layer.opacity);
}

void CanvasRenderer::drawNormalImage(ofFbo & source, float opacity) {
	if (opacity <= 0.0f) {
		return;
	}

	ofEnableAlphaBlending();
	// 画素のRGBにはすでに画素アルファが掛かっている。全体を半透明にするときはRGBとAを同じ倍率で弱める。
	ofSetColor(ofFloatColor(opacity, opacity, opacity, opacity));

	glBlendEquation(GL_FUNC_ADD);
	// アルファ乗算済みの入力なので、入力RGBにはここで再びアルファを掛けない。下の画像には残りの透過率を掛ける。
	glBlendFuncSeparate(
		GL_ONE, GL_ONE_MINUS_SRC_ALPHA,
		GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

	source.draw(0, 0);
}

}
