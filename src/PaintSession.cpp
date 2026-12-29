#include <cmath>
#include <utility>
#include <stdexcept>

#include "PaintSession.h"
#include "CanvasRenderer.h"

namespace paintcore {

// コンストラクタで初期設定paintSettingを受け取る
PaintSession::PaintSession(const paintcore::PaintSettings & paintSettings)
	: background(paintSettings.initialBackground)
	, historyManager(paintSettings.historyCapacity)
	, paintSettings(paintSettings) {
}

// 最初のレイヤー、レイヤー拡張、履歴用のGPU画像を初期化して、初期選択を確定する
// LayerExtensionを継承したクラスのオブジェクト、initialExtensionを受け取る
// このオブジェクトはGlowingDrawingで言うとフィルター
// initialExtensionが空だった場合は標準のLayerExtensionを生成し通常の描画を行う
void PaintSession::setup(std::unique_ptr<LayerExtension> initialExtension) {

    if (initialized) throw std::logic_error("PaintSession is already initialized.");

	const int initialLayerId = engine.setup(paintSettings);
	const ofFbo::Settings fboSettings = paintSettings.makeFboSettings();

	historySwapFbo.allocate(fboSettings);

	// デフォルトでは、履歴配列で最初にすべきことはただfboを用意するだけ
	historyManager.initializeEntries(
		[&fboSettings](SessionHistoryEntry & entry) {
			entry.image.allocate(fboSettings);
		});

	if (!initialExtension) initialExtension = std::make_unique<LayerExtension>();
	initialExtension->setup(getCanvasWidth(), getCanvasHeight());
	initialExtension->markDirty();

	extensions.emplace(initialLayerId, std::move(initialExtension));

	selectedLayerId = initialLayerId;
	nextLayerId = initialLayerId + 1;
	strokeLayerId = 0;
    initialized = true;
}

// 描画先のレイヤーIDとブラシ設定をストローク開始に固定
void PaintSession::beginStroke(const glm::vec2 & position) {
    if (!std::isfinite(position.x) || !std::isfinite(position.y)) return;
	if (!initialized || isDrawing()) return;
	if (!getLayer(selectedLayerId).visible) return;

    activeBrush = brushSettings;
    previewDirty = true;
	strokeLayerId = selectedLayerId;
	paintcore::Layer & layer = getLayer(strokeLayerId);

	// ストローク開始時に編集前の画像を履歴に保存
	auto& entry = pushHistory();
	entry.type = SessionHistoryType::CanvasEdit;
	entry.layerId = layer.id;
	copyFbo(layer.canvas, entry.image);

	// 線の描画開始
	engine.beginStroke(
		position,
		layer.canvas,
		activeBrush.spacingPx);
}

// 点列補間用の座標を追加
// プレビュー更新フラグをtrueに
void PaintSession::addStrokePoint(const glm::vec2 & position) {
    if (!isDrawing() || !std::isfinite(position.x) || !std::isfinite(position.y)) return;
	engine.addStrokePoint(position);
    previewDirty = true;
}

// 
// 上書き合成の前に、必要な場合だけ現在のストロークのプレビューを描き直す。
void PaintSession::drawCanvas(bool drawingFlag) {
	if (isDrawing() && (previewDirty)) {
		engine.drawStroke(activeBrush);
		getExtension(strokeLayerId).markDirty();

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

			// レイヤー拡張機能に複数枚のfboが使われるとき、不透明度を調整するために
			// 一度全てのfboをlayerOpacityFboに描きこんでから半透明にする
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

// 既存のレイヤーを消すときに、履歴を保存して対応する拡張機能(extension)も消す
// 消すというのはdeleteだけじゃなくてレイヤー追加のundoなども該当する
void PaintSession::storeLayerHistory(SessionHistoryEntry& entry, int layerIndex) {
	entry.layerIndex = layerIndex;
	entry.storedLayer = engine.takeLayerAt(layerIndex);

	
	const int id = entry.storedLayer->id;
	entry.storedExtension = std::move(extensions.at(id));
	extensions.erase(id);
}

// storeLayerHistoryで削除されたレイヤーの復元
// 元の位置にレイヤーと拡張機能(extension)を戻す
void PaintSession::restoreLayerFromHistory(SessionHistoryEntry& entry) {
	const int id = entry.storedLayer->id;

	entry.storedExtension->markDirty();
	extensions.emplace(id, std::move(entry.storedExtension));

	engine.insertLayerAt(entry.layerIndex, std::move(entry.storedLayer));
}

// UndoやRedoの際に、一時fboを介して現在画像と履歴画像を交換する
void PaintSession::swapCanvasHistory(SessionHistoryEntry& entry) {
	paintcore::Layer & layer = getLayer(entry.layerId);
	ofFbo & target = layer.canvas;

	paintcore::copyFbo(target, historySwapFbo);
	paintcore::copyFbo(entry.image, target);
	paintcore::copyFbo(historySwapFbo, entry.image);

	getExtension(layer.id).markDirty();
}

// undoやredoで既存のレイヤーを消すときに呼ばれる
// レイヤーの位置を調べてから履歴を保存する関数
// レイヤー削除時はすでに位置がわかってるから直接storeLayerHistoryを呼ぶ
void PaintSession::takeHistoryLayer(SessionHistoryEntry& entry) {
	const int layerIndex = findLayerIndex(entry.layerId);

	if (layerIndex == -1) {
		throw std::logic_error("History layer was not found.");
	}

	storeLayerHistory(entry, layerIndex);
}

// 種類に応じて操作を取り消す
// レイヤー構成を戻すときは、必要な選択やID発行状態も復元する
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

// 種類に応じて操作後の状態に進め直す
// レイヤー構成を戻すときは、必要な選択やID発行状態も復元する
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

// このSessionHistoryEntryのオブジェクトの、スロットの操作情報と、預かっていたレイヤーや拡張を解放する
// imageは次の操作にも使うため解放しない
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

// SessionHistoryEntryのオブジェクトのundoを呼び出す
// ストロークが確定するまで履歴を操作しない
void PaintSession::undo() {
	if (strokeLayerId != 0) {
		return;
	}

	historyManager.undo(*this);
}

// Redoも同様
void PaintSession::redo() {
	if (strokeLayerId != 0) {
		return;
	}

	historyManager.redo(*this);
}

// 履歴にレイヤーの内容を保存した後、fboをクリアする
void PaintSession::deleteAll() {
	if (strokeLayerId != 0) {
		return;
	}

	paintcore::Layer & layer = getLayer(selectedLayerId);

    auto& entry = pushHistory();
    entry.type = SessionHistoryType::CanvasEdit;
    entry.layerId = layer.id;
    copyFbo(layer.canvas, entry.image);

	layer.canvas.begin();
	ofClear(0, 0, 0, 0);
	layer.canvas.end();

	getExtension(layer.id).markDirty();
}

// 透明なレイヤーを選択中の位置の上に追加し、新しいIDを返す
int PaintSession::addLayer(std::unique_ptr<LayerExtension> extension) {
    if (strokeLayerId != 0) return 0;
    if (!extension) extension = std::make_unique<LayerExtension>();

	// IDと表示名を決める
	const int id = nextLayerId;
	const std::string name = "Layer" + std::to_string(id);

	// レイヤー本体を作る
	auto layer = std::make_unique<paintcore::Layer>(
		id,
		name,
		paintSettings);

	extension->setup(getCanvasWidth(), getCanvasHeight());
	extension->markDirty();

	// 現在選択中のレイヤーの上に新規レイヤーを作る
	// 選択中のレイヤーがないときは基本起動時につき、最初のレイヤーとして配列の先頭に追加
	const int selectedIndex = findLayerIndex(selectedLayerId);
	// インデックスが小さいほど上のレイヤーになるため、selectedIndexにしたら今選択中のレイヤーの上にくる
	const int insertIndex = selectedIndex >= 0 ? selectedIndex : 0;

	SessionHistoryEntry & entry = pushHistory();

	entry.type = SessionHistoryType::LayerAdded;
	entry.layerId = id;
	entry.layerIndex = insertIndex;
	entry.selectedBefore = selectedLayerId;
	entry.selectedAfter = id;
	entry.nextIdBefore = nextLayerId;
	entry.nextIdAfter = nextLayerId + 1;
	

	extensions.emplace(id, std::move(extension));

    engine.insertLayerAt(insertIndex, std::move(layer));

	++nextLayerId;
	selectedLayerId = id;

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

// 最後の入力をプレビューに反映し、ストロークをレイヤーに確定する
void PaintSession::commitStroke() {
    if (!isDrawing()) return;

    if (previewDirty) engine.drawStroke(activeBrush);

	paintcore::Layer & layer = getLayer(strokeLayerId);

	engine.commitStroke(layer.canvas);
	getExtension(layer.id).markDirty();

	strokeLayerId = 0;
}

// 固定IDで対象を指定し、一覧内の最終位置に移す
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

// 一覧から削除し、隣のレイヤーへ選択を移す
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
	SessionHistoryEntry & entry = pushHistory();

	entry.type = SessionHistoryType::LayerDeleted;
	entry.layerId = layerId;
	entry.selectedBefore = selectedLayerId;
	entry.selectedAfter = selectedAfter;

    // 削除時の位置を記録し、レイヤー本体を履歴へ預ける
	storeLayerHistory(entry, deleteIndex);

	selectedLayerId = selectedAfter;
}

// 呼び出した時点でRedo履歴を破棄し、新しいUndo履歴の書き込み先を返す
SessionHistoryEntry& PaintSession::pushHistory() {
	return historyManager.push();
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

// 選択状態に関係なく、IDで指定したレイヤーの不透明度を設定する
// 有限の入力だけ受け付け、0〜1に制限する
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

// リリース位置を点列へ追加せず、最後のドラッグまでに作った線を確定する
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

// アプリ独自の処理が成功した後、その取り消しと再実行を担当する操作を履歴に登録する
// 独自の履歴操作は、アプリごとにHistoryActionを継承して作られる派生クラスが管理するので、
// そのクラスのオブジェクトをentry.customに入れる
bool PaintSession::recordAction(std::unique_ptr<HistoryAction<PaintSession>> action) {
    if (!action || isDrawing()) return false;

    auto& entry = pushHistory();
    entry.type = SessionHistoryType::Custom;
    entry.custom = std::move(action);
    return true;
}

} // namespace paintcore
