#pragma once

// Optional native UI. PaintSession has no dependency on this class or React.
#include "BrushControls.h"
#include "ColorPicker.h"
#include "PaintSession.h"
#include "ofxGui.h"
#include "LayerList.h"
#include <algorithm>
#include <vector>

namespace paintcoreui {

struct PaintEditorLayout {
	glm::vec2 colorPickerPosition { 0.0f, 0.0f };
	glm::vec2 brushPanelPosition { 0.0f, 0.0f };
	glm::vec2 backgroundButtonPosition { 0.0f, 0.0f };

	// レイヤー欄全体の左上。
	// この位置に追加ボタン、その下に削除ボタンと一覧を配置する。
	glm::vec2 layerAreaPosition { 0.0f, 0.0f };
	int visibleLayerRows = 5;
	float backgroundWidth = 100.0f;

	glm::vec2 brushPickerSize { 256.0f, 256.0f };
	glm::vec2 brushHueSize { 256.0f, 30.0f };

	glm::vec2 brushHeaderSize { 256.0f, 18.0f };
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
	glm::vec2 layerRowSize { 256.0f, 24.0f };
	glm::vec2 layerVisibilityButtonSize { 44.0f, 20.0f };

	// スライダーを使うアプリだけ有効にする。
	bool showLayerOpacity = false;
	glm::vec2 layerOpacitySliderSize { 256.0f, 24.0f };

	float layerListTop() const {
		return layerAreaPosition.y
			+ addLayerButtonSize.y + 4.0f
			+ deleteLayerButtonSize.y + 4.0f
			+ (showLayerOpacity ? layerOpacitySliderSize.y + 4.0f : 0.0f);
	}

	float layerAreaBottom() const {
		return layerListTop() + layerRowSize.y * std::max(1, visibleLayerRows);
	}
};

class SizedBrushPanel : public ofxPanel {
public:
	void clearSizedControls() {
		ofxPanel::clear();
		controlSizes.clear();
	}

	void addSized(ofxBaseGui & control, glm::vec2 size) {
		controlSizes.push_back(size);
		ofxPanel::add(&control);
	}

	void setHeaderSize(glm::vec2 size) {
		b.width = std::max(1.0f, size.x);
		headerHeight = std::max(1.0f, size.y);
		sizeChangedCB();
	}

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

		headerRect.set(b.x, b.y, b.width, headerHeight);
		float y = headerRect.getBottom();

		if (!isMinimized()) {
			for (std::size_t i = 0; i < collection.size(); ++i) {
				const auto size = controlSizes[i];
				const float width = std::clamp(size.x, 1.0f, b.width);
				const float height = std::max(1.0f, size.y);
				collection[i]->setShape(b.x, y, width, height);
				y += height + elementSpacing;
			}
		}

		b.height = y - b.y;
		placingControls = false;
		setNeedsRedraw();
	}

private:
	std::vector<glm::vec2> controlSizes;
	float headerHeight = 18.0f;
	bool placingControls = false;
};

class PaintEditor {
public:
	paintcore::PaintSession paint;
	explicit PaintEditor(const paintcore::PaintSettings & settings = {})
		: paint(settings) { }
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

	void setup() {
		const float x = paint.canvasWidth + 8.0f;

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

	void setup(const PaintEditorLayout & initialLayout) {
		// setupは初期化時に一度だけ行う。
		if (ready) {
			return;
		}

		layout = initialLayout;
		visibleRows = std::max(1, layout.visibleLayerRows);
		backgroundControlWidth = std::max(1.0f, layout.backgroundWidth);
		paint.setup();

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

		pen.setup("Pen (off = eraser)", initialBrush.isPen);

		brushControls.setup(
			layout.brushPanelPosition.x,
			layout.brushPanelPosition.y,
			layout.brushHeaderSize.x,
			initialBrush,
			0.1f,
			8.0f,
			0.0f,
			1.0f);

		undo.setup("Undo");
		redo.setup("Redo");
		clear.setup("Clear selected layer");

		rebuildBrushPanel();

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

		// イベント登録
		clear.addListener(this, &PaintEditor::onClear);
		undo.addListener(this, &PaintEditor::onUndo);
		redo.addListener(this, &PaintEditor::onRedo);
		add.addListener(this, &PaintEditor::onAdd);
		remove.addListener(this, &PaintEditor::onRemove);
		backgroundButton.addListener(
			this, &PaintEditor::toggleBackgroundPicker);

		ready = true;
	}
	~PaintEditor() {
		if (!ready) return;
		if (layout.showLayerOpacity) {
			layerOpacitySlider.removeListener(this, &PaintEditor::onLayerOpacityChanged);
		}
		clear.removeListener(this, &PaintEditor::onClear);
		add.removeListener(this, &PaintEditor::onAdd);
		remove.removeListener(this, &PaintEditor::onRemove);
		backgroundButton.removeListener(this, &PaintEditor::toggleBackgroundPicker);
		undo.removeListener(this, &PaintEditor::onUndo);
		redo.removeListener(this, &PaintEditor::onRedo);
	}
	void draw() {
		if (panelShowsPen != static_cast<bool>(pen)) {
			rebuildBrushPanel();
		}
		picker.update();
		backgroundPicker.update();

		paint.setBackground(backgroundPicker.getColor());

		paint.draw();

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
		add.draw();
		remove.draw();

		if (layout.showLayerOpacity) {
			syncLayerOpacitySlider();
			layerOpacitySlider.draw();
		}

		ofPopStyle();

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
		if (containsUi(
				static_cast<float>(x),
				static_cast<float>(y))) {
			return;
		}
		auto settings = paint.getBrushSettings();

		settings.color = picker.getColor();
		settings.isPen = pen;

		brushControls.applyTo(settings);

		paint.setBrushSettings(settings);
		paint.pointerPressed(
			glm::vec2(static_cast<float>(x), static_cast<float>(y)));
	}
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
	void mouseScrolled(float amount) {
		if (paint.isDrawing() || draggingLayer) {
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

	bool panelShowsPen = true;
	static constexpr float controlWidth = 256.0f;

	bool picking = false;
	bool pickingBackground = false;
	LayerList layerList;
	bool draggingLayer = false;

	int visibleRows = 5;
	bool backgroundPickerVisible = false;
	float backgroundControlWidth = 100.0f;
	ofxButton backgroundButton;
	ColorPicker picker;
	ColorPicker backgroundPicker;
	SizedBrushPanel panel;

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
		panel.setHeaderSize(layout.brushHeaderSize);
	}

	ofxToggle pen;
	BrushControls brushControls;
	ofxButton undo, redo, clear, add, remove;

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

	bool containsUi(float x, float y) const {
		if (picker.bounds().inside(x, y)) {
			return true;
		}

		if (panel.getShape().inside(x, y)
			|| backgroundButton.getShape().inside(x, y)
			|| add.getShape().inside(x, y)
			|| remove.getShape().inside(x, y)
			|| layerList.bounds().inside(x, y)
			|| (layout.showLayerOpacity && layerOpacitySlider.getShape().inside(x, y))) {
			return true;
		}

		if (backgroundPickerVisible
			&& backgroundPicker.bounds().inside(x, y)) {
			return true;
		}

		return false;
	}

	void onUndo() {
		if (draggingLayer || !paint.canUndo()) {
			return;
		}

		paint.undo();

		layerList.clampScroll(
			static_cast<int>(paint.engine.getLayers().size()));
	}

	void onRedo() {
		if (draggingLayer || !paint.canRedo()) {
			return;
		}

		paint.redo();

		layerList.clampScroll(
			static_cast<int>(paint.engine.getLayers().size()));
	}
	void onClear() { paint.deleteAll(); }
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
	bool syncingLayerOpacity = false;

	void onLayerOpacityChanged(float & value) {
		if (!syncingLayerOpacity) {
			paint.setLayerOpacity(paint.getSelectedLayerId(), value);
		}
	}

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
