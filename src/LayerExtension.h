#pragma once

#include "CanvasRenderer.h"

namespace paintcore {
// レイヤーごとに独自の描画処理やフィルターを追加するための基底クラス
class LayerExtension {
public:
    virtual ~LayerExtension() = default;
    // レイヤーの前準備をするための独自処理
    virtual void setup(int width, int height) {}
    // 画像が変わったときの通知
    virtual void markDirty() {}
    // sourceには確定画像かストロークのプレビューが渡る
	// timeは時間変化のある効果用
    virtual void draw(ofFbo& source, float time) {
        CanvasRenderer::drawNormalImage(source);
    }
};
}
