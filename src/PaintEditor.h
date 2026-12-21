#pragma once

// Optional native UI. PaintSession has no dependency on this class or React.
#include "BrushControls.h"
#include "ColorPicker.h"
#include "LayerList.h"
#include "PaintSession.h"
#include "ofxGui.h"
#include <algorithm>
#include <memory>
#include <vector>

namespace paintcoreui {

// アプリから渡す標準UIの配置。位置はウィンドウ座標、サイズの2成分は幅・高さの順。
struct PaintEditorLayout {
	// ブラシ色、Brushパネル、背景ボタンの起点はそれぞれ独立に指定する。
	glm::vec2 colorPickerPosition { 0.0f, 0.0f };
	glm::vec2 brushPanelPosition { 0.0f, 0.0f };
	glm::vec2 backgroundButtonPosition { 0.0f, 0.0f };

	// レイヤー欄全体の左上。
	// この位置に追加ボタン、その下に削除ボタンと一覧を配置する。
	glm::vec2 layerAreaPosition { 0.0f, 0.0f };
	int visibleLayerRows = 5;
	// Backgroundボタンの幅。背景ピッカーの寸法を省略したときの基準にも使う。
	float backgroundWidth = 100.0f;

	// 色を選ぶ四角形と、その下のHueスライダーの表示寸法は個別に指定できる。
	glm::vec2 brushPickerSize { 256.0f, 256.0f };
	glm::vec2 brushHueSize { 256.0f, 30.0f };

	// パネル全体の幅。各ボタンやスライダーの幅はこの値を上限にする。
	float brushPanelWidth = 256.0f;
	glm::vec2 penToggleSize { 256.0f, 18.0f };
	glm::vec2 penSizeSliderSize { 256.0f, 30.0f };
	glm::vec2 penAlphaSliderSize { 256.0f, 30.0f };
	glm::vec2 eraserSizeSliderSize { 256.0f, 30.0f };
	glm::vec2 eraserAlphaSliderSize { 256.0f, 30.0f };
	glm::vec2 undoButtonSize { 256.0f, 18.0f };
	glm::vec2 redoButtonSize { 256.0f, 18.0f };
	glm::vec2 clearButtonSize { 256.0f, 18.0f };

	float backgroundButtonHeight = 30.0f;
	// 0の成分は既存のbackgroundWidthを使う。
	glm::vec2 backgroundPickerSize { 0.0f, 0.0f };
	glm::vec2 backgroundHueSize { 0.0f, 30.0f };

	glm::vec2 addLayerButtonSize { 256.0f, 30.0f };
	glm::vec2 deleteLayerButtonSize { 256.0f, 30.0f };
	// レイヤー一覧の一行の幅と高さ。行中のON/OFFボタンはこの矩形内に収まる寸法を使う。
	glm::vec2 layerRowSize { 256.0f, 24.0f };
	glm::vec2 layerVisibilityButtonSize { 44.0f, 20.0f };

	// スライダーを使うアプリだけ有効にする。
	bool showLayerOpacity = false;
	glm::vec2 layerOpacitySliderSize { 256.0f, 24.0f };

	bool showLayerPanel = true;

	float minimumBrushSize = 0.1f;
	float maximumBrushSize = 8.0f;
	float minimumBrushAlpha = 0.0f;
	float maximumBrushAlpha = 1.0f;

	// レイヤーのボタンや不透明度スライダーを積み上げた後の一覧の開始位置。余白は各段の後ろに4px。
	float layerListTop() const {
		return layerAreaPosition.y
			+ addLayerButtonSize.y + 4.0f
			+ deleteLayerButtonSize.y + 4.0f
			+ (showLayerOpacity ? layerOpacitySliderSize.y + 4.0f : 0.0f);
	}

	// 表示行数と行高から、別のUIを下へ置くときの基準位置を返す。
	float layerAreaBottom() const {
		return layerListTop() + layerRowSize.y * std::max(1, visibleLayerRows);
	}
};

// ofxPanelのイベントと描画機能を使いながら、各子要素の指定寸法を保つ。
class SizedBrushPanel : public ofxPanel {
public:
	// 同じUI部品を再登録する前に、パネル内の参照とそれに対応する寸法をクリアする。
	void clearSizedControls() {
		ofxPanel::clear();
		controlSizes.clear();
	}

	// 登録順を保ち、ofxGuiの要素と寸法が同じ添字で対応するようにする。
	void addSized(ofxBaseGui & control, glm::vec2 size) {
		controlSizes.push_back(size);
		ofxPanel::add(&control);
	}

	void setPanelWidth(float width) {
		b.width = std::max(1.0f, width);
		sizeChangedCB();
	}

	// パネルをドラッグした場合も、子要素を新しい位置に合わせて並べ直す。
	// ↑このコメントは誤りです
	// Brushパネルのヘッダーは無効なのでドラッグ移動はできない。座標をコードから変更したときに子要素を並べ直す。
	void setPosition(float x, float y) override {
		b.setPosition(x, y);
		sizeChangedCB();
	}

	void setPosition(const glm::vec3 & position) override {
		setPosition(position.x, position.y);
	}

	void sizeChangedCB() override {
		if (placingControls) {
			return;
		}
		placingControls = true;

		// ヘッダーの高さを足さず、パネル上端から部品を並べる。
		float y = b.y;
		for (std::size_t i = 0; i < collection.size(); ++i) {
			const auto size = controlSizes[i];
			const float width = std::clamp(size.x, 1.0f, b.width);
			const float height = std::max(1.0f, size.y);
			collection[i]->setShape(b.x, y, width, height);
			y += height + elementSpacing;
		}

		b.height = y - b.y;
		placingControls = false;
		setNeedsRedraw();
	}

private:
	// ofxGuiが内部で幅をそろえても、指定されたサイズを再適用できるよう保存する。
	std::vector<glm::vec2> controlSizes;
	bool placingControls = false;
};

// PaintSessionの処理を標準UIに接続し、入力を色選択、レイヤー操作、キャンバス描画に振り分ける。
class PaintEditor {
private:
	std::unique_ptr<paintcore::PaintSession> ownedPaint;

public:
	paintcore::PaintSession & paint;

	explicit PaintEditor(const paintcore::PaintSettings & settings = {})
		: ownedPaint(std::make_unique<paintcore::PaintSession>(settings))
		, paint(*ownedPaint) {
	}

	// 呼び出し側で初期化済みのセッションを使用する。
	// セッションは、このエディターより長く生存させる。
	explicit PaintEditor(paintcore::PaintSession & session)
		: paint(session) {
	}

	PaintEditor(const PaintEditor &) = delete;
	PaintEditor & operator=(const PaintEditor &) = delete;

	// setup()の後に呼ぶ。
	// sizeの単位は従来どおりで、直径はsize * 50px。
	void setBrushSizeRange(
		float initialSize,
		float minimumSize,
		float maximumSize) {

		brushControls.penSize.setMin(minimumSize);
		brushControls.penSize.setMax(maximumSize);
		brushControls.penSize = ofClamp(initialSize, minimumSize, maximumSize);
	}

	// 配置を受け取らない場合はキャンバスの右側を起点に標準配置を組み立てる。
	void setup() {
		const float x = paint.getCanvasWidth() + 8.0f;

		PaintEditorLayout defaultLayout;
		defaultLayout.colorPickerPosition = { x, 20.0f };
		defaultLayout.brushPanelPosition = { x, 484.0f };
		defaultLayout.backgroundButtonPosition = { x, 312.0f };
		defaultLayout.layerAreaPosition = {
			x + defaultLayout.brushPickerSize.x + 16.0f,
			20.0f
		};

		setup(defaultLayout);
	}

	// レイアウトをコピーしてからセッションと各ウィジェットを用意し、イベントを接続する。
	void setup(const PaintEditorLayout & initialLayout) {
		// setupは初期化時に一度だけ行う。
		if (ready) {
			return;
		}

		layout = initialLayout;
		visibleRows = std::max(1, layout.visibleLayerRows);
		backgroundControlWidth = std::max(1.0f, layout.backgroundWidth);
		if (ownedPaint) {
			paint.setup();
		}

		const auto & initialBrush = paint.getBrushSettings();

		// ブラシ色
		picker.setup(
			layout.colorPickerPosition.x,
			layout.colorPickerPosition.y,
			layout.brushPickerSize,
			layout.brushHueSize);
		picker.setColor(initialBrush.color);

		// 背景色
		backgroundButton.setup("Background");
		backgroundButton.setSize(backgroundControlWidth, layout.backgroundButtonHeight);
		backgroundButton.setPosition(
			layout.backgroundButtonPosition.x,
			layout.backgroundButtonPosition.y);

		const auto backgroundDimension = [this](float value) {
			return value > 0.0f ? value : backgroundControlWidth;
		};

		backgroundPicker.setup(
			layout.backgroundButtonPosition.x,
			backgroundButton.getShape().getBottom() + 4.0f,
			{ backgroundDimension(layout.backgroundPickerSize.x),
				backgroundDimension(layout.backgroundPickerSize.y) },
			{ backgroundDimension(layout.backgroundHueSize.x),
				layout.backgroundHueSize.y });
		backgroundPicker.setColor(paint.getBackground());

		backgroundPickerVisible = false;
		backgroundPicker.setEnabled(false);

		// Brushパネル内の部品
		panel.setup(
			"Brush", "",
			layout.brushPanelPosition.x,
			layout.brushPanelPosition.y);
		panel.disableHeader();

		pen.setup("Pen (off = eraser)", initialBrush.isPen);

		brushControls.setup(
			layout.brushPanelPosition.x,
			layout.brushPanelPosition.y,
			layout.brushPanelWidth,
			initialBrush,
			layout.minimumBrushSize,
			layout.maximumBrushSize,
			layout.minimumBrushAlpha,
			layout.maximumBrushAlpha);

		undo.setup("Undo");
		redo.setup("Redo");
		clear.setup("Clear selected layer");

		rebuildBrushPanel();

		if (layout.showLayerPanel) {
			// レイヤー操作ボタンはBrushパネルへ追加しない。
			const float layerX = layout.layerAreaPosition.x;
			const float layerY = layout.layerAreaPosition.y;

			add.setup("Add layer");
			add.setSize(layout.addLayerButtonSize.x, layout.addLayerButtonSize.y);
			add.setPosition(layerX, layerY);

			remove.setup("Delete selected layer");
			remove.setSize(layout.deleteLayerButtonSize.x, layout.deleteLayerButtonSize.y);
			remove.setPosition(layerX, add.getShape().getBottom() + 4.0f);

			if (layout.showLayerOpacity) {
				layerOpacitySlider.setup("Layer opacity", 1.0f, 0.0f, 1.0f,
					layout.layerOpacitySliderSize.x, layout.layerOpacitySliderSize.y);
				layerOpacitySlider.setPosition(layerX, remove.getShape().getBottom() + 4.0f);
				layerOpacitySlider.addListener(this, &PaintEditor::onLayerOpacityChanged);
			}

			layerList.setup(layerX, layout.layerListTop(), layout.layerRowSize.x, layout.layerRowSize.y, visibleRows);
		}

		// イベント登録
		clear.addListener(this, &PaintEditor::onClear);
		undo.addListener(this, &PaintEditor::onUndo);
		redo.addListener(this, &PaintEditor::onRedo);
		if (layout.showLayerPanel) {
			add.addListener(this, &PaintEditor::onAdd);
			remove.addListener(this, &PaintEditor::onRemove);
		}
		backgroundButton.addListener(
			this, &PaintEditor::toggleBackgroundPicker);

		ready = true;
	}
	// 登録したコールバックを明示的に解除して、破棄後にこのエディターが呼ばれないようにする。
	~PaintEditor() {
		if (!ready) return;
		if (layout.showLayerPanel && layout.showLayerOpacity) {
			layerOpacitySlider.removeListener(this, &PaintEditor::onLayerOpacityChanged);
		}
		clear.removeListener(this, &PaintEditor::onClear);
		if (layout.showLayerPanel) {
			add.removeListener(this, &PaintEditor::onAdd);
			remove.removeListener(this, &PaintEditor::onRemove);
		}
		backgroundButton.removeListener(this, &PaintEditor::toggleBackgroundPicker);
		undo.removeListener(this, &PaintEditor::onUndo);
		redo.removeListener(this, &PaintEditor::onRedo);
	}
	// ブラシモードと色を更新してキャンバスを描き、その後にウィジェットとレイヤー一覧を重ねる。
	void draw() {
		updateUi();
		paint.draw();
		drawUi();
	}

	void updateUi() {
		if (panelShowsPen != static_cast<bool>(pen)) {
			rebuildBrushPanel();
		}

		// 色相が変わったときは、選択中の彩度と明度を使ってブラシ色を更新する。
		picker.update();
		backgroundPicker.update();
		paint.setBackground(backgroundPicker.getColor());
	}

	void drawUi() {
		ofPushStyle();
		ofEnableAlphaBlending();

		ofSetColor(255);

		ofDrawBitmapString(
			"Brush color",
			layout.colorPickerPosition.x,
			layout.colorPickerPosition.y - 6.0f);

		picker.drawPicker();
		picker.drawSelection();
		picker.drawHueSlider();

		backgroundButton.draw();
		if (backgroundPickerVisible) {
			backgroundPicker.drawPicker();
			backgroundPicker.drawSelection();
			backgroundPicker.drawHueSlider();
		}

		panel.draw();
		if (layout.showLayerPanel) {
			add.draw();
			remove.draw();

			if (layout.showLayerOpacity) {
				syncLayerOpacitySlider();
				layerOpacitySlider.draw();
			}
		}

		ofPopStyle();

		if (!layout.showLayerPanel) return;

		const auto & layers = paint.engine.getLayers();
		const int layerCount = static_cast<int>(layers.size());

		// 削除やUndo／Redoによって枚数が変わっても、表示位置を有効範囲に収める。
		layerList.clampScroll(layerCount);

		ofPushStyle();
		ofFill();

		// 行がない部分も含めた一覧の背景。
		ofSetColor(40);
		ofDrawRectangle(layerList.bounds());

		for (int i = 0; i < visibleRows; ++i) {
			// 画面に見えている行番号を、スクロール位置を足してレイヤー配列の添字へ変換する。
			const int index = layerList.firstVisibleIndex() + i;
			if (index >= layerCount) {
				break;
			}

			const auto & layer = *layers[index];
			const auto rect = layerList.rowRect(i);
			const bool selected = layer.id == paint.getSelectedLayerId();

			ofSetColor(
				selected ? ofColor(70, 120, 180) : ofColor(60));
			ofDrawRectangle(rect);

			// 非表示レイヤーは名前を少し暗くする。
			ofSetColor(layer.visible ? 255 : 150);
			ofDrawBitmapString(
				layer.name,
				rect.x + 6.0f,
				rect.getCenter().y + 5.0f);

			// 表示切り替えボタン
			const auto buttonRect = visibilityButtonRect(i);

			ofSetColor(
				layer.visible ? ofColor(65, 135, 85) : ofColor(45));
			ofDrawRectangle(buttonRect);

			ofSetColor(255);
			ofDrawBitmapString(
				layer.visible ? "ON" : "OFF",
				buttonRect.x + 8.0f,
				buttonRect.getCenter().y + 5.0f);
		}

		ofPopStyle();
	}
	// 押下先で操作を決める。カラーピッカーやレイヤー操作欄のクリックを、新しい筆跡として扱わない。
	void mousePressed(int x, int y, int button) {
		if (button != OF_MOUSE_BUTTON_LEFT || paint.isDrawing()) return;

		picking = picker.contains(x, y);
		pickingBackground = backgroundPickerVisible && backgroundPicker.contains(x, y);

		if (picking) {
			picker.select(x, y);
			return;
		}

		if (pickingBackground) {
			backgroundPicker.select(x, y);
			return;
		}

		if (layout.showLayerPanel) {
			const auto & layers = paint.engine.getLayers();
			const int layerCount = static_cast<int>(layers.size());

			layerList.clampScroll(layerCount);
			layerList.cancelDrag();
			draggingLayer = false;

			if (layerList.bounds().inside(x, y)) {
				for (int i = 0; i < visibleRows; ++i) {
					const int index = layerList.firstVisibleIndex() + i;
					if (index >= layerCount) {
						break;
					}

					if (!layerList.rowRect(i).inside(x, y)) {
						continue;
					}

					const auto & layer = *layers[index];
					const int layerId = layer.id;

					// ボタンでは表示だけを切り替える。
					// 選択変更やドラッグ開始は行わない。
					if (visibilityButtonRect(i).inside(x, y)) {
						paint.setLayerVisible(layerId, !layer.visible);
						return;
					}

					// 行のそれ以外の部分は、従来どおり選択・並べ替えに使う。
					if (paint.selectLayer(layerId)) {
						layerList.beginDrag(layerId);
						draggingLayer = true;
					}

					break;
				}

				// 一覧内の空白を押した場合も、描画処理には渡さない。
				return;
			}
		}

		if (containsUi(
				static_cast<float>(x),
				static_cast<float>(y))) {
			return;
		}
		// 既存の間隔・角度などの設定を土台に、UIで操作したブラシの値だけを更新してから描画を始める。
		auto settings = paint.getBrushSettings();

		settings.color = picker.getColor();
		settings.isPen = pen;

		brushControls.applyTo(settings);

		paint.setBrushSettings(settings);
		paint.pointerPressed(
			glm::vec2(static_cast<float>(x), static_cast<float>(y)));
	}
	// 押下時に始まった操作を継続する。ピッカーの場合は矩形外までドラッグしても座標を色の範囲へ丸める。
	void mouseDragged(int x, int y, int button) {
		if (button != OF_MOUSE_BUTTON_LEFT) {
			return;
		}

		if (draggingLayer) {
			return;
		}

		if (picking) {
			picker.select(x, y);
		} else if (pickingBackground) {
			backgroundPicker.select(x, y);
		} else {
			paint.pointerDragged(
				glm::vec2(static_cast<float>(x), static_cast<float>(y)));
		}
	}
	// レイヤー並べ替えの確定と筆跡の確定を分ける。色選択はここでドラッグ状態を解除する。
	void mouseReleased(int x, int y, int button) {
		if (button != OF_MOUSE_BUTTON_LEFT) {
			return;
		}

		picking = false;
		pickingBackground = false;

		if (draggingLayer) {
			const int layerCount = static_cast<int>(paint.engine.getLayers().size());

			const auto request = layerList.endDrag(x, y, layerCount);

			draggingLayer = false;

			if (request.layerId != 0
				&& request.destinationIndex >= 0) {
				paint.moveLayer(
					request.layerId,
					request.destinationIndex);
			}

			return;
		}

		paint.pointerReleased();
	}
	// カーソルが一覧の範囲にあるときだけレイヤーをスクロールする。
	void mouseScrolled(float amount) {
		if (!layout.showLayerPanel || paint.isDrawing() || draggingLayer) {
			return;
		}

		if (!layerList.bounds().inside(
				ofGetMouseX(), ofGetMouseY())) {
			return;
		}

		layerList.scroll(
			amount,
			static_cast<int>(paint.engine.getLayers().size()));
	}
	// Ctrl+ZをUndo、Ctrl+Shift+ZをRedoとしてPaintSessionの操作へ渡す。
	void keyPressed(int key) {
		if (!ofGetKeyPressed(OF_KEY_CONTROL)) {
			return;
		}

		const bool isZ = key == 'z' || key == 'Z' || key == 26;

		if (!isZ) {
			return;
		}

		if (ofGetKeyPressed(OF_KEY_SHIFT)) {
			onRedo();
		} else {
			onUndo();
		}
	}

private:
	bool ready = false;
	PaintEditorLayout layout;

	// 現在表示しているスライダーの組み合わせ。ペンのトグルと異なったフレームで組み直す。
	bool panelShowsPen = true;
	static constexpr float controlWidth = 256.0f;

	// 押下から離すまで続く色選択を示す。ブラシ色と背景色では独立のピッカーを使う。
	bool picking = false;
	bool pickingBackground = false;
	LayerList layerList;
	bool draggingLayer = false;

	int visibleRows = 5;
	// 背景色選択欄を展開中かどうか。閉じた状態では色スライダーへのマウス入力も無効にする。
	bool backgroundPickerVisible = false;
	float backgroundControlWidth = 100.0f;
	ofxButton backgroundButton;
	ColorPicker picker;
	ColorPicker backgroundPicker;
	SizedBrushPanel panel;

	// UIの再登録だけを行い、ペンと消しゴムの設定値を持つスライダー自体は使い回す。
	void rebuildBrushPanel() {
		panel.clearSizedControls();
		panel.setName("Brush");

		brushControls.penSize.unregisterMouseEvents();
		brushControls.penAlpha.unregisterMouseEvents();
		brushControls.eraserSize.unregisterMouseEvents();
		brushControls.eraserAlpha.unregisterMouseEvents();

		panel.addSized(pen, layout.penToggleSize);

		panelShowsPen = static_cast<bool>(pen);
		if (panelShowsPen) {
			panel.addSized(brushControls.penSize, layout.penSizeSliderSize);
			panel.addSized(brushControls.penAlpha, layout.penAlphaSliderSize);
		} else {
			panel.addSized(brushControls.eraserSize, layout.eraserSizeSliderSize);
			panel.addSized(brushControls.eraserAlpha, layout.eraserAlphaSliderSize);
		}

		panel.addSized(undo, layout.undoButtonSize);
		panel.addSized(redo, layout.redoButtonSize);
		panel.addSized(clear, layout.clearButtonSize);
		panel.setPanelWidth(layout.brushPanelWidth);
	}

	ofxToggle pen;
	BrushControls brushControls;
	ofxButton undo, redo, clear, add, remove;

	// 各行の右寄りにON/OFFボタンの矩形を作る。描画と入力判定で同じ関数を使い、クリック位置を一致させる。
	ofRectangle visibilityButtonRect(int visibleRow) const {
		const auto row = layerList.rowRect(visibleRow);
		const float width = std::clamp(layout.layerVisibilityButtonSize.x,
			1.0f, std::max(1.0f, row.width - 4.0f));
		const float height = std::clamp(layout.layerVisibilityButtonSize.y,
			1.0f, std::max(1.0f, row.height - 4.0f));
		const float rightMargin = std::min(4.0f, row.width - width);

		return ofRectangle(
			row.getRight() - rightMargin - width,
			row.getCenter().y - height * 0.5f,
			width, height);
	}

	// キャンバスへの入力を遮る矩形をまとめて判定する。表示中の背景ピッカーや任意のスライダーも対象。
	bool containsUi(float x, float y) const {
		if (picker.bounds().inside(x, y)
			|| panel.getShape().inside(x, y)
			|| backgroundButton.getShape().inside(x, y)) {
			return true;
		}

		if (layout.showLayerPanel
			&& (add.getShape().inside(x, y)
				|| remove.getShape().inside(x, y)
				|| layerList.bounds().inside(x, y)
				|| (layout.showLayerOpacity
					&& layerOpacitySlider.getShape().inside(x, y)))) {
			return true;
		}

		return backgroundPickerVisible && backgroundPicker.bounds().inside(x, y);
	}

	void onUndo() {
		if (draggingLayer || !paint.canUndo()) {
			return;
		}

		paint.undo();

		if (layout.showLayerPanel) {
			layerList.clampScroll(
				static_cast<int>(paint.engine.getLayers().size()));
		}
	}

	void onRedo() {
		if (draggingLayer || !paint.canRedo()) {
			return;
		}

		paint.redo();

		if (layout.showLayerPanel) {
			layerList.clampScroll(
				static_cast<int>(paint.engine.getLayers().size()));
		}
	}
	void onClear() { paint.deleteAll(); }
	// 新しいレイヤーを追加し、枚数が変わった後の一覧スクロール位置を補正する。
	void onAdd() {
		if (paint.isDrawing()) {
			return;
		}

		layerList.cancelDrag();
		draggingLayer = false;

		paint.addLayer();

		layerList.clampScroll(
			static_cast<int>(paint.engine.getLayers().size()));
	}

	// 選択中のレイヤーを削除する。削除可否と次の選択先はPaintSessionが決める。
	void onRemove() {
		if (paint.isDrawing()) {
			return;
		}

		layerList.cancelDrag();
		draggingLayer = false;

		paint.deleteLayer(paint.getSelectedLayerId());

		layerList.clampScroll(
			static_cast<int>(paint.engine.getLayers().size()));
	}

	void toggleBackgroundPicker() {
		backgroundPickerVisible = !backgroundPickerVisible;
		backgroundPicker.setEnabled(backgroundPickerVisible);

		if (!backgroundPickerVisible) {
			pickingBackground = false;
		}
	}

	ofxFloatSlider layerOpacitySlider;
	// 選択の変更でスライダーを同期したとき、その値を再度レイヤーへ書き戻さないためのガード。
	bool syncingLayerOpacity = false;

	// ユーザー操作で変化した値を、その時点で選択されているレイヤーへ反映する。
	void onLayerOpacityChanged(float & value) {
		if (!syncingLayerOpacity) {
			paint.setLayerOpacity(paint.getSelectedLayerId(), value);
		}
	}

	// 選択、削除、Undoなどで対象が変わっても、スライダーは選択レイヤーの保存値を示す。
	void syncLayerOpacitySlider() {
		const int id = paint.getSelectedLayerId();
		if (paint.findLayerIndex(id) < 0) {
			return;
		}

		const float opacity = paint.getLayer(id).opacity;
		if (static_cast<float>(layerOpacitySlider) != opacity) {
			syncingLayerOpacity = true;
			layerOpacitySlider = opacity;
			syncingLayerOpacity = false;
		}
	}
};
}
