#pragma once

#include "ofMain.h"

namespace paintcore {

// ソフト全体の設定
// 縦横比、色形式、履歴キャパ、ストロークの途中保存の間隔
struct PaintSettings {
	// 画素ベースのキャンバスサイズ。UIやウィンドウの実寸とは別に指定する。
	int width = 800;
	int height = 600;
	// キャンバスや履歴に使うGPU画像の内部形式。既定はRGBAの各成分を浮動小数で保存する。
	int internalFormat = GL_RGBA32F;
	// 保持する履歴の件数。strokeChunkSizeは長いストロークを途中保存するまでのスタンプ数。
	int historyCapacity = 20;
	std::size_t strokeChunkSize = 10;

	// 同じキャンバスの画像同士で寸法と形式が一致するよう、共通の設定に変換する。
	ofFbo::Settings makeFboSettings() const;
};

}
