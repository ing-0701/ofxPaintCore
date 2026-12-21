#include <cmath>
#include <utility>
#include <stdexcept>

#include "PaintSession.h"
#include "CanvasRenderer.h"

namespace paintcore {

// 設定と履歴の枠の数を決める。GPU画像の確保はsetupまで遅らせる。
PaintSession::PaintSession(const paintcore::PaintSettings & settings)
	: background(settings.initialBackground)
	, historyManager(settings.historyCapacity)
	, paintSettings(settings) {
}

PaintSession::PaintSession(int mainWidth, int mainHeight)
	: PaintSession(paintcore::PaintSettings { mainWidth, mainHeight }) {
}

// 最初のレイヤー、レイヤー拡張、履歴用のGPU画像を初期化して、初期選択を確定する。
void PaintSession::setup(std::unique_ptr<LayerExtension> filter) {

    if (initialized) throw std::logic_error("PaintSession is already initialized.");
	const int initialLayerId = engine.setup(paintSettings);
	const ofFbo::Settings fboSettings = paintSettings.makeFboSettings();

	historySwapFbo.allocate(fboSettings);

	historyManager.initializeEntries(
		[&fboSettings](SessionHistoryEntry & entry) {
			entry.image.allocate(fboSettings);
		});

	if (!filter) filter = std::make_unique<LayerExtension>();
	filter->setup(getCanvasWidth(), getCanvasHeight());
	filter->markDirty();

	extensions.emplace(initialLayerId, std::move(filter));

	selectedLayerId = initialLayerId;
	nextLayerId = initialLayerId + 1;
	strokeLayerId = 0;
    initialized = true;
}

// 描画先のレイヤーIDとストローク用設定を押下時に固定する。途中でUIの値が変わっても混ざらない。
void PaintSession::beginStroke(const glm::vec2 & position) {
    if (!std::isfinite(position.x) || !std::isfinite(position.y)) return;
	if (!initialized || isDrawing()) return;
	if (!getLayer(selectedLayerId).visible) return;
    activeBrush = brushSettings;
    previewDirty = true;
    previewReady = false;
	strokeLayerId = selectedLayerId;
	paintcore::Layer & layer = getLayer(strokeLayerId);

	engine.beginStroke(
		position,
		layer.canvas,
		activeBrush.spacingPx);
}

// 有効な入力を点列の補間処理へ渡す。プレビューは次回に必要になった時点で更新する。
void PaintSession::addStrokePoint(const glm::vec2 & position) {
    if (!isDrawing() || !std::isfinite(position.x) || !std::isfinite(position.y)) return;
	engine.addStrokePoint(position);
    previewDirty = true;
}

// 上書き合成の前に、必要な場合だけ現在のストロークのプレビューを描き直す。
void PaintSession::drawCanvas(bool drawingFlag) {
	if (isDrawing() && (!previewReady || previewDirty)) {
		engine.drawStroke(activeBrush);
		getExtension(strokeLayerId).markDirty();

		previewReady = true;
		previewDirty = false;
	}

	const float time = ofGetElapsedTimef();
	const int previewLayerId = drawingFlag ? strokeLayerId : 0;

	paintcore::CanvasRenderer::draw(
		engine,
		previewLayerId,
		[this, time](const paintcore::Layer & layer, ofFbo & source) {
			// 0なら合成を省き、1なら中間FBOを経由せずに描く。
			if (layer.opacity <= 0.0f) {
				return;
			}

			auto & extension = getExtension(layer.id);
			if (layer.opacity >= 1.0f) {
				extension.draw(source, time);
				return;
			}

			// レイヤー拡張の描画全体に1回だけ不透明度を適用するため、透明な中間画像に描く。必要になった初回に確保する。
			if (!layerOpacityFbo.isAllocated()) {
				layerOpacityFbo.allocate(paintSettings.makeFboSettings());
			}

			layerOpacityFbo.begin();
			ofClear(0, 0, 0, 0);
			extension.draw(source, time);
			layerOpacityFbo.end();

			paintcore::CanvasRenderer::drawNormalImage(layerOpacityFbo, layer.opacity);
		});
}

// レイヤー画像を複製せず、一覧から取り出したオブジェクトと拡張を履歴に預ける。
void PaintSession::storeLayerHistory(SessionHistoryEntry& entry, int layerIndex) {
	entry.layerIndex = layerIndex;
	entry.storedLayer = engine.takeLayerAt(layerIndex);

	
	const int id = entry.storedLayer->id;
	entry.storedExtension = std::move(extensions.at(id));
	extensions.erase(id);
}

// 保存した位置に同じレイヤーを戻す。拡張には、復帰後に表示を更新できるよう変更を通知する。
void PaintSession::restoreLayerFromHistory(SessionHistoryEntry& entry) {
	const int id = entry.storedLayer->id;

	entry.storedExtension->markDirty();
	extensions.emplace(id, std::move(entry.storedExtension));

	engine.insertLayerAt(entry.layerIndex, std::move(entry.storedLayer));
}

// 一時FBOを介して現在画像と履歴画像を交換する。同じ処理をUndoとRedoの両方に使用する。
void PaintSession::swapCanvasHistory(SessionHistoryEntry& entry) {
	paintcore::Layer & layer = getLayer(entry.layerId);
	ofFbo & target = layer.canvas;

	paintcore::copyFbo(target, historySwapFbo);
	paintcore::copyFbo(entry.image, target);
	paintcore::copyFbo(historySwapFbo, entry.image);

	getExtension(layer.id).markDirty();
}

// レイヤーの位置を調べてから履歴を保存する関数
// レイヤー削除時はすでに位置がわかってるから直接storeLayerHistoryを呼ぶ
void PaintSession::takeHistoryLayer(SessionHistoryEntry& entry) {
	const int layerIndex = findLayerIndex(entry.layerId);

	if (layerIndex == -1) {
		throw std::logic_error("History layer was not found.");
	}

	storeLayerHistory(entry, layerIndex);
}

// 種類に応じて操作を取り消す。レイヤー構成を戻すときは、必要な選択やID発行状態も復元する。
void SessionHistoryEntry::undo(PaintSession& tool) {
	switch (type) {
	case SessionHistoryType::Custom:
        if (custom) custom->undo(tool);
        break;
	case SessionHistoryType::CanvasEdit:
		tool.swapCanvasHistory(*this);
		break;

	case SessionHistoryType::LayerAdded:
		tool.takeHistoryLayer(*this);
		tool.selectedLayerId = selectedBefore;
		tool.nextLayerId = nextIdBefore;
		break;

	case SessionHistoryType::LayerDeleted:
		tool.restoreLayerFromHistory(*this);
		tool.selectedLayerId = selectedBefore;
		break;
	}
}

// Undoで預けた画像またはレイヤーを使い、操作後の状態に進め直す。
void SessionHistoryEntry::redo(PaintSession & tool) {
	switch (type) {
	case SessionHistoryType::Custom:
        if (custom) custom->redo(tool);
        break;
	case SessionHistoryType::CanvasEdit:
		tool.swapCanvasHistory(*this);
		break;

	case SessionHistoryType::LayerAdded:
		tool.restoreLayerFromHistory(*this);
		tool.selectedLayerId = selectedAfter;
		tool.nextLayerId = nextIdAfter;
		break;

	case SessionHistoryType::LayerDeleted:
		tool.takeHistoryLayer(*this);
		tool.selectedLayerId = selectedAfter;
		break;
	}
}

// スロットの操作情報と、預かっていたレイヤーや拡張を解放する。imageの確保は次の操作にも使う。
void SessionHistoryEntry::reset() {
    custom.reset();
	storedLayer.reset();
	storedExtension.reset();

	type = SessionHistoryType::CanvasEdit;
	layerId = 0;
	layerIndex = 0;
	selectedBefore = 0;
	selectedAfter = 0;
	nextIdBefore = 0;
	nextIdAfter = 0;
}

// ストロークが確定するまで履歴を操作しない。
void PaintSession::undo() {
	if (strokeLayerId != 0) {
		return;
	}

	historyManager.undo(*this);
}

// Redoも同じ条件で、再実行できる位置があるかは履歴側が判定する。
void PaintSession::redo() {
	if (strokeLayerId != 0) {
		return;
	}

	historyManager.redo(*this);
}

// 透明で塗りつぶす前の画像を履歴にコピーし、レイヤーの選択と順番を保ったまま画素だけ消す。
void PaintSession::deleteAll() {
	if (strokeLayerId != 0) {
		return;
	}

	paintcore::Layer & layer = getLayer(selectedLayerId);

    auto& entry = prepareHistory();
    entry.type = SessionHistoryType::CanvasEdit;
    entry.layerId = layer.id;
    copyFbo(layer.canvas, entry.image);

	layer.canvas.begin();
	ofClear(0, 0, 0, 0);
	layer.canvas.end();
    finishHistory();

	getExtension(layer.id).markDirty();
}

// 透明なレイヤーを選択中の位置の上に追加し、新しいIDを返す。描画中は追加せず0を返す。
int PaintSession::addLayer(std::unique_ptr<LayerExtension> filter, bool recordHistory) {
    if (strokeLayerId != 0) return 0;
    if (!filter) filter = std::make_unique<LayerExtension>();

	// IDと表示名を決める
	const int id = nextLayerId;
	const std::string name = "Layer" + std::to_string(id);

	// レイヤー本体を作る
	auto layer = std::make_unique<paintcore::Layer>(
		id,
		name,
		paintSettings);

	filter->setup(getCanvasWidth(), getCanvasHeight());
	filter->markDirty();

	// 現在選択中のレイヤーの上に新規レイヤーを作る
	// 選択中のレイヤーがないときは基本起動時につき最初のレイヤーを生成
	const int selectedIndex = findLayerIndex(selectedLayerId);
	const int insertIndex = selectedIndex >= 0 ? selectedIndex : 0;

	if (recordHistory) {
		SessionHistoryEntry & entry = prepareHistory();

		entry.type = SessionHistoryType::LayerAdded;
		entry.layerId = id;
		entry.layerIndex = insertIndex;
		entry.selectedBefore = selectedLayerId;
		entry.selectedAfter = id;
		entry.nextIdBefore = nextLayerId;
		entry.nextIdAfter = nextLayerId + 1;
	}

	extensions.emplace(id, std::move(filter));

    engine.insertLayerAt(insertIndex, std::move(layer));

	++nextLayerId;
	selectedLayerId = id;

	if (recordHistory) {
		finishHistory();
	} else {
        // An unrecorded structural edit must not leave old actions targeting reused IDs.
        clearHistory();
    }

	return id;
}

int PaintSession::findLayerIndex(int layerId) const {
	return engine.findLayerIndex(layerId);
}

paintcore::Layer & PaintSession::getLayer(int layerId) {
	return engine.getLayer(layerId);
}

LayerExtension& PaintSession::getExtension(int layerId) {
	return *extensions.at(layerId);
}

// 最後の入力がまだプレビューに反映されていない場合はここで描画する。元画像を履歴に保存してから確定する。
void PaintSession::commitStroke() {
    if (!isDrawing()) return;
    if (!previewReady || previewDirty) engine.drawStroke(activeBrush);
	paintcore::Layer & layer = getLayer(strokeLayerId);

    auto& entry = prepareHistory();
    entry.type = SessionHistoryType::CanvasEdit;
    entry.layerId = layer.id;
    copyFbo(layer.canvas, entry.image);
	engine.commitStroke(layer.canvas);
    finishHistory();
	getExtension(layer.id).markDirty();

	strokeLayerId = 0;
}

// 固定IDで対象を指定し、一覧内の最終位置に移す。現在の実装では移動そのものは履歴に追加しない。
void PaintSession::moveLayer(int id, int index) {
	if (isDrawing()) {
		return;
	}

	const int oldIndex = findLayerIndex(id);
	const int layerCount = static_cast<int>(engine.getLayers().size());

	if (oldIndex < 0
		|| index < 0
		|| index >= layerCount
		|| oldIndex == index) {
		return;
	}

	engine.moveLayer(id, index);
}

// 一覧から削除し、隣のレイヤーへ選択を移す。画像と拡張はUndoに備えて履歴へ預ける。
void PaintSession::deleteLayer(int layerId) {
	const auto & layers = engine.getLayers();

	// 描画中と、最後の1枚になった場合は削除しない
	if (strokeLayerId != 0 || layers.size() <= 1) {
		return;
	}

	const int layerCount = static_cast<int>(layers.size());
	const int deleteIndex = findLayerIndex(layerId);

	if (deleteIndex == -1) {
		return;
	}

	// 削除後に、どのレイヤーを選択するか決める
	int selectedAfter = selectedLayerId;

	if (selectedLayerId == layerId) {
		if (deleteIndex + 1 < layerCount) {
			selectedAfter = layers[deleteIndex + 1]->id;
		} else {
			selectedAfter = layers[deleteIndex - 1]->id;
		}
	}

	// 削除操作を履歴に記録する
	SessionHistoryEntry & entry = prepareHistory();

	entry.type = SessionHistoryType::LayerDeleted;
	entry.layerId = layerId;
	entry.selectedBefore = selectedLayerId;
	entry.selectedAfter = selectedAfter;

    // 削除時の位置を記録し、レイヤー本体を履歴へ預ける
	storeLayerHistory(entry, deleteIndex);

    selectedLayerId = selectedAfter;

	finishHistory();
}

// 作業用の履歴を準備する。Redoの破棄はfinishHistoryで確定した時だけ行う。
SessionHistoryEntry& PaintSession::prepareHistory() {
	return historyManager.prepare();
}

void PaintSession::finishHistory() {
	historyManager.finish();
}

void PaintSession::clearHistory() {
	historyManager.clear();
}


bool PaintSession::selectLayer(int id) {
    if (isDrawing() || findLayerIndex(id) < 0) return false;
    selectedLayerId = id;
    return true;
}

bool PaintSession::setLayerVisible(int id, bool visible) {
	if (isDrawing() || findLayerIndex(id) < 0) {
		return false;
	}

	// 表示状態はレイヤーに保持する。この操作自体は履歴に登録しない。
	getLayer(id).visible = visible;
	return true;
}

// 選択と独立にIDで指定して表示倍率を設定する。有限の入力だけ受け付け、0〜1に制限する。
bool PaintSession::setLayerOpacity(int id, float opacity) {
	if (isDrawing() || findLayerIndex(id) < 0 || !std::isfinite(opacity)) {
		return false;
	}

	// 画素のアルファはそのまま保持し、表示合成時にこの値を使う。
	getLayer(id).opacity = ofClamp(opacity, 0.0f, 1.0f);
	return true;
}

bool PaintSession::pointerPressed(const glm::vec2& p) {
	if (!initialized || isDrawing() || p.x < 0 || p.y < 0 || p.x >= getCanvasWidth() || p.y >= getCanvasHeight())
        return false;
    beginStroke(p);
    return isDrawing();
}
void PaintSession::pointerDragged(const glm::vec2& p) { addStrokePoint(p); }
// リリース位置を点列へ追加せず、最後のドラッグまでに作った線を確定する。
void PaintSession::pointerReleased() { commitStroke(); }
// 背景色を先に描き、その上へ確定画像と必要なプレビューを合成する。
void PaintSession::draw() {
    ofPushStyle();
    ofFill();
    ofEnableAlphaBlending();
    glBlendEquation(GL_FUNC_ADD);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    ofSetColor(background);
	ofDrawRectangle(0, 0, getCanvasWidth(), getCanvasHeight());
    drawCanvas(isDrawing());
    ofPopStyle();
}
// アプリ独自の処理が成功した後、その取り消しと再実行を担当する操作を履歴に登録する。
bool PaintSession::recordAction(std::unique_ptr<HistoryAction<PaintSession>> action) {
    if (!action || isDrawing()) return false;
    auto& entry = prepareHistory();
    entry.type = SessionHistoryType::Custom;
    entry.custom = std::move(action);
    finishHistory();
    return true;
}

} // namespace paintcore
