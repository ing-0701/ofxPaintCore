#pragma once

#include "ofMain.h"
#include <algorithm>

namespace paintcoreui {

// ドラッグ終了時に、移動対象の固定IDと配列内の移動先を返す。初期値は無効な操作を表す。
struct LayerMoveRequest {
	int layerId = 0;
	int destinationIndex = -1;
};

// レイヤー一覧の配置、スクロール位置、ドラッグ中の対象を管理する。実際の描画と移動は呼び出し側が行う。
class LayerList {
public:
	// 全体の表示矩形と一行ごとの高さを決め、スクロールとドラッグの状態を初期化する。
	void setup(
		float x,
		float y,
		float width,
		float rowHeight,
		int visibleRows) {

		rowHeight_ = std::max(1.0f, rowHeight);
		visibleRows_ = std::max(1, visibleRows);

		rect_.set(
			x,
			y,
			std::max(1.0f, width),
			rowHeight_ * visibleRows_);

		firstVisible_ = 0;
		draggedLayerId_ = 0;
	}

	const ofRectangle & bounds() const {
		return rect_;
	}

	// 見えている行の番号を、ウィンドウ上の行矩形に変換する。レイヤー配列における番号とは別。
	ofRectangle rowRect(int visibleRow) const {
		return ofRectangle(
			rect_.x,
			rect_.y + visibleRow * rowHeight_,
			rect_.width,
			rowHeight_);
	}

	int firstVisibleIndex() const {
		return firstVisible_;
	}

	// 表示範囲が一覧の末尾を越えないよう、追加・削除・Undoなどの後に位置を補正する。
	void clampScroll(int layerCount) {
		const int maximum = std::max(0, layerCount - visibleRows_);

		firstVisible_ = std::clamp(firstVisible_, 0, maximum);
	}

	// 縦スクロールの符号で表示先頭を1行ずつ動かす。
	void scroll(float scrollY, int layerCount) {
		if (scrollY > 0) {
			--firstVisible_;
		} else if (scrollY < 0) {
			++firstVisible_;
		}

		clampScroll(layerCount);
	}

	void beginDrag(int layerId) {
		draggedLayerId_ = layerId;
	}

	void cancelDrag() {
		draggedLayerId_ = 0;
	}

	// ドロップ先から表示行を求め、スクロール位置を足してレイヤー配列での移動先へ変換する。
	LayerMoveRequest endDrag(
		float x,
		float y,
		int layerCount) {

		LayerMoveRequest request;

		const int layerId = draggedLayerId_;
		draggedLayerId_ = 0;

		if (layerId == 0 || !rect_.inside(x, y)) {
			return request;
		}

		clampScroll(layerCount);

		const int row = static_cast<int>(
			(y - rect_.y) / rowHeight_);

		const int destination = firstVisible_ + row;

		// 一覧の外や、レイヤーが存在しない空白には移動しない
		if (row < 0 || row >= visibleRows_
			|| destination < 0 || destination >= layerCount) {
			return request;
		}

		request.layerId = layerId;
		request.destinationIndex = destination;
		return request;
	}

private:
	ofRectangle rect_;
	float rowHeight_ = 46.0f;
	int visibleRows_ = 4;
	// 現在の表示先頭の配列添字と、ドラッグ中の固定IDを保持する。ドラッグなしのIDは0。
	int firstVisible_ = 0;
	int draggedLayerId_ = 0;
};

}
