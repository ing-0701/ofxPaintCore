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

// UndoとRedoが扱う操作の種類
// 画像編集(線や消しゴムの描画)、レイヤーの追加・削除、アプリ独自の操作
enum class SessionHistoryType {
	CanvasEdit,
	LayerAdded,
	LayerDeleted,
    Custom
};

class PaintSession;

// 1操作分の履歴の復元情報
struct SessionHistoryEntry : public paintcore::HistoryAction<PaintSession> {

	// HistoryManagerで履歴操作をするのに必要な三つの関数
	// 種類に応じて操作を取り消す
	// レイヤー構成を戻すときは、必要な選択やID発行状態も復元する
	void undo(PaintSession & tool) override;
	// 種類に応じて操作後の状態に進め直す
	// レイヤー構成を戻すときは、必要な選択やID発行状態も復元する
	void redo(PaintSession & tool) override;
	// このSessionHistoryEntryのオブジェクトの、スロットの操作情報と、預かっていたレイヤーや拡張を解放する
	// imageは次の操作にも使うため解放しない
	void reset();

	SessionHistoryType type = SessionHistoryType::CanvasEdit;
	int layerId = 0;

	ofFbo image;
	std::unique_ptr<paintcore::Layer> storedLayer;
	std::unique_ptr<LayerExtension> storedExtension;

	int layerIndex = 0;

	// 操作前後の選択レイヤーのID
	// この値をもとに、履歴操作後の選択レイヤーを決める
	int selectedBefore = 0;
	int selectedAfter = 0;

	// 操作前後の、次に発行するレイヤー番号
	int nextIdBefore = 0;
	int nextIdAfter = 0;

	// アプリ独自の復元処理
    std::unique_ptr<paintcore::HistoryAction<PaintSession>> custom;
};

// アプリから使うペイント操作の窓口
// 選択、レイヤー、履歴、プレビューの状態を整合させる
class PaintSession {
public:

	// コンストラクタで初期設定paintSettingを受け取る
	explicit PaintSession(
		const paintcore::PaintSettings & paintSettings = paintcore::PaintSettings {});
	PaintSession(int mainWidth, int mainHeight);

	// 最初のレイヤー、レイヤー拡張、履歴用のGPU画像を初期化して、初期選択を確定する
	// LayerExtensionを継承したクラスのオブジェクト、initialExtensionを受け取る
	// このオブジェクトはGlowingDrawingで言うとフィルター
	// initialExtensionが空だった場合は標準のLayerExtensionを生成し通常の描画を行う
	void setup(std::unique_ptr<LayerExtension> initialExtension = {});
	virtual ~PaintSession() = default;

	// 上書き合成の前に、必要な場合だけ現在のストロークのプレビューを描き直す。
	void drawCanvas(bool drawingFlag);

	// SessionHistoryEntryのオブジェクトのundoを呼び出す
	// ストロークが確定するまで履歴を操作しない
	void undo();
	// Redoも同様
	void redo();

	// 履歴にレイヤーの内容を保存した後、fboをクリアする
	void deleteAll();

	int getCanvasWidth() const {
		return paintSettings.width;
	}

	int getCanvasHeight() const {
		return paintSettings.height;
	}

    int getSelectedLayerId() const { return selectedLayerId; }

    bool selectLayer(int id);

	bool setLayerVisible(int id, bool visible);

	// 選択状態に関係なく、IDで指定したレイヤーの不透明度を設定する
	// 有限の入力だけ受け付け、0〜1に制限する
	bool setLayerOpacity(int id, float opacity);

	bool isDrawing() const { return strokeLayerId != 0; }
    bool canUndo() const { return !isDrawing() && historyManager.canUndo(); }
    bool canRedo() const { return !isDrawing() && historyManager.canRedo(); }
    const paintcore::PaintSettings& getSettings() const { return paintSettings; }

    void setBrushSettings(const paintcore::BrushSettings& brushSettings) { this->brushSettings = brushSettings; }
    const paintcore::BrushSettings& getBrushSettings() const { return brushSettings; }

    bool pointerPressed(const glm::vec2& canvasPosition);
    void pointerDragged(const glm::vec2& canvasPosition);

    // リリース位置を点列へ追加せず、最後のドラッグまでに作った線を確定する
    void pointerReleased();

    // 背景色を先に描き、その上へ確定画像と必要なプレビューを合成する。
    void draw();

	void setBackground(const ofColor & value) { background = value; }
    const ofColor& getBackground() const { return background; }

    // アプリ独自の処理が成功した後、その取り消しと再実行を担当する操作を履歴に登録する
    // 独自の履歴操作は、アプリごとにHistoryActionを継承して作られる派生クラスが管理するので、
    // そのクラスのオブジェクトをentry.customに入れる
    bool recordAction(std::unique_ptr<paintcore::HistoryAction<PaintSession>> action);

	int findLayerIndex(int layerId) const;

	paintcore::Layer & getLayer(int layerId);
	LayerExtension & getExtension(int layerId);

	// 最後の入力をプレビューに反映し、ストロークをレイヤーに確定する
	void commitStroke();

	// 透明なレイヤーを選択中の位置の上に追加し、新しいIDを返す
	int addLayer(std::unique_ptr<LayerExtension> extension = {});

	// 固定IDで対象を指定し、一覧内の最終位置に移す
	void moveLayer(int layerId, int destinationIndex);

	// 一覧から削除し、隣のレイヤーへ選択を移す
	void deleteLayer(int layerId);

	// 呼び出した時点でRedo履歴を破棄し、新しいUndo履歴の書き込み先を返す
	SessionHistoryEntry & pushHistory();
	void clearHistory();



	// 描画先のレイヤーIDとブラシ設定をストローク開始に固定
	void beginStroke(const glm::vec2 & position);
	// 点列補間用の座標を追加
	// プレビュー更新フラグをtrueに
	void addStrokePoint(const glm::vec2 & position);

	paintcore::PaintEngine engine;


private:
    // Undo・Redoで画像を交換する一時領域
    ofFbo historySwapFbo;

	// レイヤー拡張機能に複数枚のfboが使われるとき、不透明度を調整するために
	// 一度全てのfboをlayerOpacityFboに描きこんでから半透明にする
	ofFbo layerOpacityFbo;

    // 現在の選択、次に発行するID、ストローク開始時の対象を区別する
	// strokeLayerIdの0は描画していない状態
    int selectedLayerId = 0;
    int nextLayerId = 1;
    int strokeLayerId = 0;

	bool initialized = false;

	// プレビューにまだ反映されていない変更(座標の追加)があるか
	bool previewDirty = false;

	// 基本のブラシの設定
	// 次のストロークに適用される
	// UIなどで値が更新されるのはこっち
	paintcore::BrushSettings brushSettings {};
	// 実際のストロークの設定
	// 描画の直前でbrushSettingsを代入して使う
	paintcore::BrushSettings activeBrush = brushSettings;

	ofColor background;

	// 既存のレイヤーを消すときに、履歴を保存して対応する拡張機能(extension)も消す
	// 消すというのはdeleteだけじゃなくてレイヤー追加のundoなども該当する
	void storeLayerHistory(SessionHistoryEntry & entry, int layerIndex);

	// storeLayerHistoryで削除されたレイヤーの復元
	// 元の位置にレイヤーと拡張機能(extension)を戻す
	void restoreLayerFromHistory(SessionHistoryEntry & entry);

	// レイヤーの拡張機能(GlowingDrawingで言うフィルター)を連想配列(辞書型)で保存
	// レイヤーのIDがキーとなる
	std::unordered_map<int, std::unique_ptr<LayerExtension>> extensions;

	// SessionHistoryEntryに対して、このクラスのプライベートメンバ変数にアクセスを許可
	friend struct SessionHistoryEntry;

	// UndoやRedoの際に、一時fboを介して現在画像と履歴画像を交換する
	void swapCanvasHistory(SessionHistoryEntry & entry);

	// undoやredoで既存のレイヤーを消すときに呼ばれる
	// レイヤーの位置を調べてから履歴を保存する関数
	// レイヤー削除時はすでに位置がわかってるから直接storeLayerHistoryを呼ぶ
	void takeHistoryLayer(SessionHistoryEntry & entry);
	paintcore::HistoryManager<SessionHistoryEntry> historyManager;

	paintcore::PaintSettings paintSettings;
};

} // namespace paintcore
