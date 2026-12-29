#include "CanvasRenderer.h"

namespace paintcore {

void CanvasRenderer::draw(
	PaintEngine & engine,
	int previewLayerId,
	const DrawLayer & drawLayer) {

	// レイヤーの配列を取得(普通のvector)
	const auto & layers = engine.getLayers();

	// 順番に描画
	for (auto it = layers.rbegin(); it != layers.rend(); ++it) {
		const Layer & layer = **it;

		// 非表示レイヤーは描画処理をしない
		if (!layer.visible) {
			continue;
		}

		// ストローク中だけ、そのレイヤーの画像をプレビュー用画像に置き換える
		ofFbo & source = (layer.id == previewLayerId)
			? engine.getStrokePreview()
			: (*it)->canvas;

		drawLayer(layer, source);
	}
}

// デフォルト描画方式
void CanvasRenderer::drawNormalLayer(const Layer & layer, ofFbo & source) {
	drawNormalImage(source, layer.opacity);
}

// FBOを、指定された不透明度で上書き合成
void CanvasRenderer::drawNormalImage(ofFbo & source, float opacity) {
	if (opacity <= 0.0f) {
		return;
	}

	ofEnableAlphaBlending();
	// 画素のRGBにはすでに画素アルファが掛かっている
	// 全体を半透明にするときはRGBとAを同じ倍率で弱める
	ofSetColor(ofFloatColor(opacity, opacity, opacity, opacity));

	glBlendEquation(GL_FUNC_ADD);
	// アルファ乗算済みの入力なので、入力RGBにはここで再びアルファを掛けない
	// 下の画像には残りの透過率を掛ける。
	glBlendFuncSeparate(
		GL_ONE, GL_ONE_MINUS_SRC_ALPHA,
		GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

	source.draw(0, 0);
}

}
