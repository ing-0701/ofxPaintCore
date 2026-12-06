#pragma once

#include "CanvasRenderer.h"

namespace paintcore {
// Optional app-owned behavior. A Layer itself never owns or depends on this.
// The session keeps this object with its layer when undo temporarily removes it.
// アプリ独自の表示処理やフィルターをPaintSessionに結びつける拡張口。標準動作では元画像をそのまま合成する。
class LayerExtension {
public:
    virtual ~LayerExtension() = default;
    // レイヤー作成時の準備に使う。必要なら同じ寸法の作業用画像などをここで用意する。
    virtual void setup(int width, int height) {}
    // 画像が変わったときの通知。効果をキャッシュしている拡張は次回の描画で再計算できる。
    virtual void markDirty() {}
    // sourceには確定画像かストロークのプレビューが渡る。timeは時間変化のある効果用。
    virtual void draw(ofFbo& source, float time) {
        CanvasRenderer::drawNormalImage(source);
    }
};
}
