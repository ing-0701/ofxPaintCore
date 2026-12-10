#include "PaintEngine.h"

#include <stdexcept>
#include <utility>

namespace paintcore {
// 最初の透明レイヤーと必要な作業用FBOを確保し、初期選択用にそのレイヤーのIDを返す。
int PaintEngine::setup(const PaintSettings & settings) {
	if (initialized || !layers.empty()) {
		throw std::logic_error(
			"PaintEngine::setup must be called once before adding layers."
		);
	}

	const ofFbo::Settings fboSettings = settings.makeFboSettings();

	auto initialLayer = std::make_unique<Layer>(
		1,
		"Layer1",
		settings);

	allocateStrokeBuffers(fboSettings);
	clearStroke();

	layers.push_back(std::move(initialLayer));
	strokeChunkSize = std::max<std::size_t>(1, settings.strokeChunkSize);
	initialized = true;
	return layers.front()->id;
}

void PaintEngine::allocateStrokeBuffers(const ofFbo::Settings & settings) {
	preFbo2D.allocate(settings);
	strokeCheckpointFbo.allocate(settings);
}

// 新しい描画と合成すると透明部分の値が変わるため、履歴や途中保存では合成を止めてコピーする。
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

// スタンプ点と描画開始位置をリセットする。確定済みのレイヤー画像はこの関数では変更しない。
void PaintEngine::clearStroke() {
	points.clear();
	strokePointStartIndex = 0;
}

// 新しいストロークのIDを発行し、操作開始時点の画像を土台として保存する。
void PaintEngine::beginStroke(const glm::vec2 & position, ofFbo& canvas, float spacingPx) {
	clearStroke();
    ++strokeId;
    stampIndexOffset = 0;
	strokeSampler.beginStroke(position, points, spacingPx);
	// チェックポイントにレイヤー全体を保存
	// 描画中の線がある程度たまるたびにチェックポイントに追加
	//描画中の線自体はpreFbo2Dに描かれている
	copyFbo(canvas, strokeCheckpointFbo);
}

void PaintEngine::addStrokePoint(const glm::vec2 & position) {
	strokeSampler.addStrokePoint(position, points);
}

// 途中保存済みの点を飛ばしながら、各点の通し番号を渡してブラシを描画する。
void PaintEngine::drawPendingPoints(const BrushSettings & settings) const {
	brush.draw(points, strokePointStartIndex, settings, strokeId, stampIndexOffset);
}

// 毎回同じ土台から未保存の点を描く。プレビューが更新されるたびにアルファが二重に重なることを防ぐ。
void PaintEngine::drawStroke(const BrushSettings& settings) {
	ofFill();

	preFbo2D.begin();
	ofClear(0, 0, 0, 0);

	// 途中保存した画像を土台にする
	ofDisableAlphaBlending();
	ofSetColor(255, 255, 255, 255);
	strokeCheckpointFbo.draw(0, 0);

	// 土台の上に未保存のブラシテクスチャを描く
	ofEnableAlphaBlending();
	drawPendingPoints(settings);

	preFbo2D.end();

	// 長いストロークは途中でプレビューを土台へ移し、次回に描き直す点の数を抑える。
	if (needsCheckpoints()) {
		copyFbo(preFbo2D, strokeCheckpointFbo);
		checkpointSaved();
	}
}

// キャンバスに重ねて表示する、未確定の最新画像を返す。
// ↑このコメントは誤りです
// プレビューには確定済みの画像も含まれる。合成時は対象レイヤーの確定画像をこのFBOに差し替える。
ofFbo& PaintEngine::getStrokePreview() {
	return preFbo2D;
}

// 最後のプレビューをレイヤーの確定画像として保存し、点列を解放する。
void PaintEngine::commitStroke(ofFbo& canvas) {
	copyFbo(preFbo2D, canvas);
	clearStroke();
}

// 接続のためだけに残した点を除いて、未保存の点を数える。
bool PaintEngine::needsCheckpoints() const {
	return points.size() - strokePointStartIndex >= strokeChunkSize;
}

// 前半を画像に移したため、点列は最後の点だけ残す。通し番号は次回のスタンプに引き継ぐ。
void PaintEngine::checkpointSaved() {
	// 次の点との補間に使うため、最後の座標だけ残す
	// ↑このコメントは誤りです
	// 曲線の続きに必要な座標と距離はStrokeSamplerが保持する。ここでは描画済みの末尾を点列の先頭に残し、通し番号の起点として扱う。
	const glm::vec2 lastPoint = points.back();
    stampIndexOffset += points.size() - 1;
	points.clear();
	points.push_back(lastPoint);
	// 残した点はすでに画像へ描画済みなので、再描画しない
	strokePointStartIndex = 1;
}

const std::vector<std::unique_ptr<Layer>>& PaintEngine::getLayers() const {
	return layers;
}

// 並べ替えで変わらないIDを、その時点の一覧の添字に解決する。
int PaintEngine::findLayerIndex(int layerId) const {
	for (int i = 0; i < static_cast<int>(layers.size()); i++) {
		if (layers[i]->id == layerId) {
			return i;
		}
	}
	return -1;
}

// 有効なIDが前提の取得。未確認のIDから読む場合はfindLayerIndexで存在を先に調べる。
Layer& PaintEngine::getLayer(int layerId) {
	const int index = findLayerIndex(layerId);
	if (index == -1) {
		throw std::out_of_range("Layer ID was not found.");
	}
	return *layers[index];
}

void PaintEngine::insertLayerAt(int index, std::unique_ptr<Layer> layer) {
	if (index < 0 || index > static_cast<int>(layers.size())) {
		throw std::out_of_range("Layer insertion index is out of range.");
	}

	layers.insert(layers.begin() + index, std::move(layer));
}

// 画像を含むレイヤーの所有権を呼び出し元へ移す。履歴に保持する場合はオブジェクト自体が残る。
std::unique_ptr<Layer> PaintEngine::takeLayerAt(int index) {
	if (index < 0 || index >= static_cast<int>(layers.size())) {
		throw std::out_of_range("Layer index is out of range.");
	}

	auto layer = std::move(layers[index]);
	layers.erase(layers.begin() + index);

	return layer;
}

// 同じレイヤーを指定された最終位置へ差し込み直す。IDや画像はそのまま。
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
