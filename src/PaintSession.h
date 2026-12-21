#pragma once


#include "ofMain.h"
#include "LayerExtension.h"
#include "PaintLayer.h"
#include "PaintEngine.h"
#include "HistoryAction.h"
#include "HistoryManager.h"
#include "PaintSettings.h"

#include <memory>
#include <vector>
#include <unordered_map>

namespace paintcore {

// UndoとRedoが扱う操作の種類。画像の編集、レイヤー構成の変更、アプリ独自の操作を識別する。
enum class SessionHistoryType {
	CanvasEdit,
	LayerAdded,
	LayerDeleted,
    Custom
};

class PaintSession;

// 1操作分の復元情報。操作に必要な種類のデータだけを使用する。
struct SessionHistoryEntry : public paintcore::HistoryAction<PaintSession> {
	void undo(PaintSession & tool) override;
	void redo(PaintSession & tool) override;
	void reset();

	SessionHistoryType type = SessionHistoryType::CanvasEdit;
	int layerId = 0;
	// 画素編集の前後どちらかの状態を保存し、Undo・Redoのたびに現在の画像と交換する。
	ofFbo image;

	// UNDOで取り除いたレイヤーを預かる
	std::unique_ptr<paintcore::Layer> storedLayer;
	// レイヤーが一覧から外れている間は、その拡張も同じ履歴に保持する。
	std::unique_ptr<LayerExtension> storedExtension;

	// 配列内の位置
	int layerIndex = 0;

	// 操作前後の選択状態
	int selectedBefore = 0;
	int selectedAfter = 0;

	// 操作前後の、次に発行するレイヤー番号
	int nextIdBefore = 0;
	int nextIdAfter = 0;
    std::unique_ptr<paintcore::HistoryAction<PaintSession>> custom;
};

// アプリから使うペイント操作の窓口。選択、レイヤー、履歴、プレビューの状態を整合させる。
class PaintSession {
public:

	explicit PaintSession(
		const paintcore::PaintSettings & settings = paintcore::PaintSettings {});
	PaintSession(int mainWidth, int mainHeight);

	// GPUが使えるようになった時点で呼ぶ。初期レイヤーの拡張をアプリから渡せる。
	void setup(std::unique_ptr<LayerExtension> initialExtension = {});
	virtual ~PaintSession() = default;

	// 背景色を含めず、表示対象のレイヤーを上書き合成する。drawingFlagで描画途中の画像を含めるか指定する。
	// ↑このコメントは誤りです
	// 背景色を含めず、各レイヤーを拡張が指定する方式で合成する。drawingFlagはストローク中のレイヤーをプレビューに差し替える指定。
	void drawCanvas(bool drawingFlag);
	void undo();
	void redo();
	// 選択中のレイヤーの全画素を透明にする。レイヤー自体は残り、画素編集の履歴に記録される。
	void deleteAll();

	int getCanvasWidth() const {
		return paintSettings.width;
	}

	int getCanvasHeight() const {
		return paintSettings.height;
	}

    int getSelectedLayerId() const { return selectedLayerId; }
    bool selectLayer(int id);
	// 表示するかどうかと、表示する場合の不透明度は別の設定。どちらも元画像は書き換えない。
	bool setLayerVisible(int id, bool visible);
	bool setLayerOpacity(int id, float opacity);
    bool isDrawing() const { return strokeLayerId != 0; }
    bool canUndo() const { return !isDrawing() && historyManager.canUndo(); }
    bool canRedo() const { return !isDrawing() && historyManager.canRedo(); }
    const paintcore::PaintSettings& getSettings() const { return paintSettings; }

    // High-level API: set a brush, press, drag, release. No separate preview call required.
    void setBrushSettings(const paintcore::BrushSettings& settings) { brushSettings = settings; }
    const paintcore::BrushSettings& getBrushSettings() const { return brushSettings; }
    // 押下位置をキャンバス座標として受け取る。範囲外や描画中など、開始できない場合はfalseを返す。
    bool pointerPressed(const glm::vec2& canvasPosition);
    void pointerDragged(const glm::vec2& canvasPosition);
    void pointerReleased();
    void draw();
	void setBackground(const ofColor & value) { background = value; }
    const ofColor& getBackground() const { return background; }
    // Record an app-specific action AFTER the app successfully applied it.
    bool recordAction(std::unique_ptr<paintcore::HistoryAction<PaintSession>> action);

	// レイヤーIDから現在の配列位置を返す。見つからなければ-1。
	int findLayerIndex(int layerId) const;

	// IDからレイヤー本体やフィルターを取得する
	paintcore::Layer & getLayer(int layerId);
	LayerExtension & getExtension(int layerId);
	// 描画途中の画像を、対象レイヤーへ確定する
	void commitStroke();

	// レイヤーを追加し、IDを返す
	int addLayer(std::unique_ptr<LayerExtension> extension = {}, bool recordHistory = true);

	// 指定したレイヤーを、移動後の配列位置へ移す
	void moveLayer(int layerId, int destinationIndex);

	void deleteLayer(int layerId);

	SessionHistoryEntry & prepareHistory();
	void finishHistory();
	void clearHistory();



	void beginStroke(const glm::vec2 & position);
	void addStrokePoint(const glm::vec2 & position);

	paintcore::PaintEngine engine;


private:
    // Undo・Redoで画像を交換する一時領域。元画像を上書きする前にコピーをとる。
    ofFbo historySwapFbo;
	// 半透明のレイヤー拡張をいったん描く先。複数のレイヤーで使い回す。
	ofFbo layerOpacityFbo;
    // 現在の選択、次に発行するID、ストローク開始時の対象を区別する。strokeLayerIdの0は描画していない状態。
    int selectedLayerId = 0;
    int nextLayerId = 1;
    int strokeLayerId = 0;
    bool initialized = false;
    // 入力追加で描き直しが必要かと、利用できるプレビューが既にあるかを別々に保持する。
    bool previewDirty = false;
    bool previewReady = false;
	// 基本のブラシの設定
	paintcore::BrushSettings brushSettings {}; // 描画中のブラシの設定
	// ↑このコメントは誤りです
	// brushSettingsは次のストロークに使う設定。描画中は押下時にコピーしたactiveBrushを参照する。
	// 線の描画中にどんなUI操作をしてもそのストロークの一貫性を保つ
	paintcore::BrushSettings activeBrush = brushSettings;
    // キャンバス表示時に最背面へ描く色。各レイヤーのFBOには保存しない。
    ofColor background;
	void storeLayerHistory(SessionHistoryEntry & entry, int layerIndex);
	void restoreLayerFromHistory(SessionHistoryEntry & entry);
	// idというキーを使ってフィルターを検索するための連想配列
	std::unordered_map<int, std::unique_ptr<LayerExtension>> extensions;

	// SessionHistoryEntryに対して、このクラスのプライベートメンバ変数にアクセスを許可
	friend struct SessionHistoryEntry;

	void swapCanvasHistory(SessionHistoryEntry & entry);
	void takeHistoryLayer(SessionHistoryEntry & entry);
	paintcore::HistoryManager<SessionHistoryEntry> historyManager;

	paintcore::PaintSettings paintSettings;
};

} // namespace paintcore
