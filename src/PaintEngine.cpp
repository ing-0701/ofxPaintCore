#include "PaintEngine.h"

#include <stdexcept>
#include <utility>

namespace paintcore {

// レイヤー1と作業用FBOを確保し、初期選択用にレイヤー1のIDを返す
int PaintEngine::setup(const PaintSettings & paintSettings) {

	if (initialized || !layers.empty()) {
		throw std::logic_error(
			"PaintEngine::setup must be called once before adding layers."
		);
	}

	// PaintSettingsに保持されたfboの初期化情報を取得
	const ofFbo::Settings fboSettings = paintSettings.makeFboSettings();

	auto initialLayer = std::make_unique<Layer>(
		1,
		"Layer1",
		paintSettings);

	allocateStrokeBuffers(fboSettings);
	clearStroke();

	layers.push_back(std::move(initialLayer));
	strokeChunkSize = std::max<std::size_t>(1, paintSettings.strokeChunkSize);
	initialized = true;
	return layers.front()->id;
}

// プレビュー用と途中保存用のFBOを、キャンバスと同じ設定で用意
void PaintEngine::allocateStrokeBuffers(const ofFbo::Settings & settings) {
	preFbo2D.allocate(settings);
	strokeCheckpointFbo.allocate(settings);
}

// sourceの内容をdestinationにコピー
void copyFbo(ofFbo& source, ofFbo& destination) {
	ofPushStyle();

	destination.begin();
	ofClear(0, 0, 0, 0);
	ofDisableAlphaBlending();
	ofSetColor(255, 255, 255, 255);
	source.draw(0, 0);
	destination.end();

	ofPopStyle();
}

// ストロークの座標と通し番号をリセット
void PaintEngine::clearStroke() {
	points.clear();
	stampIndexOffset = 0;
}

// ストロークIDを更新し、描画開始時点の画像を土台として保存
void PaintEngine::beginStroke(const glm::vec2 & position, ofFbo& canvas, float spacingPx) {
	clearStroke();
    ++strokeId;
	strokeSampler.beginStroke(position, points, spacingPx);
	// チェックポイントにレイヤー全体を保存
	// 描画中の線がある程度たまるたびにチェックポイントに追加
	//描画中の線自体はpreFbo2Dに描かれている
	copyFbo(canvas, strokeCheckpointFbo);
}

void PaintEngine::addStrokePoint(const glm::vec2 & position) {
	strokeSampler.addStrokePoint(position, points);
}

// 未保存のpointsに、各点の通し番号を渡してブラシを描画
void PaintEngine::drawPendingPoints(const BrushSettings & brushSettings) const {
	brush.draw(points, brushSettings, strokeId, stampIndexOffset);
}

// 毎回同じ土台から未保存の点を描く
void PaintEngine::drawStroke(const BrushSettings& brushSettings) {
	ofFill();

	preFbo2D.begin();
	ofClear(0, 0, 0, 0);

	// 途中保存した画像を土台にする
	ofDisableAlphaBlending();
	ofSetColor(255, 255, 255, 255);
	strokeCheckpointFbo.draw(0, 0);

	// 土台の上に未保存のブラシテクスチャを描く
	ofEnableAlphaBlending();
	drawPendingPoints(brushSettings);

	preFbo2D.end();

	// ストロークが長くなっていたら、描画処理軽量化のために、途中でプレビューを土台へ移す
	if (needsCheckpoints()) {
		copyFbo(preFbo2D, strokeCheckpointFbo);
		checkpointSaved();
	}
}

// 線の描画中に、その線も含めてレイヤーの画像を返す
ofFbo& PaintEngine::getStrokePreview() {
	return preFbo2D;
}

// 最後のプレビューをレイヤーの確定画像として保存し、点列を解放
void PaintEngine::commitStroke(ofFbo& canvas) {
	copyFbo(preFbo2D, canvas);
	clearStroke();
}

// 未保存のスタンプ数が指定数に達したら途中保存する
bool PaintEngine::needsCheckpoints() const {
	return points.size() >= strokeChunkSize;
}

// 途中保存したスタンプ数を記録し、保存済みの座標を破棄する
void PaintEngine::checkpointSaved() {
	stampIndexOffset += points.size();
	points.clear();
}

const std::vector<std::unique_ptr<Layer>>& PaintEngine::getLayers() const {
	return layers;
}

// とあるIDのレイヤーの配列indexを取得
int PaintEngine::findLayerIndex(int layerId) const {
	for (int i = 0; i < static_cast<int>(layers.size()); i++) {
		if (layers[i]->id == layerId) {
			return i;
		}
	}
	return -1;
}

// とあるIDのレイヤーの実体を取得
Layer& PaintEngine::getLayer(int layerId) {
	const int index = findLayerIndex(layerId);
	if (index == -1) {
		throw std::out_of_range("Layer ID was not found.");
	}
	return *layers[index];
}

// レイヤーの新規作成、undo/redo、レイヤーの並べ替え時に呼ばれる挿入処理
void PaintEngine::insertLayerAt(int index, std::unique_ptr<Layer> layer) {
	if (index < 0 || index > static_cast<int>(layers.size())) {
		throw std::out_of_range("Layer insertion index is out of range.");
	}

	layers.insert(layers.begin() + index, std::move(layer));
}

// 画像を含むレイヤーの所有権を呼び出し元へ移す
// これによってレイヤーのオブジェクト自体を履歴に残せる
std::unique_ptr<Layer> PaintEngine::takeLayerAt(int index) {
	if (index < 0 || index >= static_cast<int>(layers.size())) {
		throw std::out_of_range("Layer index is out of range.");
	}

	auto layer = std::move(layers[index]);
	layers.erase(layers.begin() + index);

	return layer;
}

// レイヤーの配列内での移動
void PaintEngine::moveLayer(int layerId, int destinationIndex) {
	const int count = static_cast<int>(layers.size());
	if (destinationIndex < 0 || destinationIndex >= count) {
		return;
	}

	const int sourceIndex = findLayerIndex(layerId);
	if (sourceIndex == -1 || sourceIndex == destinationIndex) {
		return;
	}

	auto layer = takeLayerAt(sourceIndex);
	insertLayerAt(destinationIndex, std::move(layer));
}

}
