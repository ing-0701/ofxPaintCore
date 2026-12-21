#pragma once

#include "ofMain.h"

namespace paintcore {

// ソフト全体の設定
// 縦横比、色形式、履歴キャパ、ストロークの途中保存の間隔
struct PaintSettings {
	// キャンバスのサイズ
	int width = 800;
	int height = 600;
	// キャンバスや履歴に使うGPU画像の内部形式(RGBA、浮動小数)
	int internalFormat = GL_RGBA32F;
	// 保持する履歴の件数
	int historyCapacity = 20;
	// 長いストロークを途中保存するまでのスタンプ数
	std::size_t strokeChunkSize = 10;
	// キャンバスの初期背景色
	ofColor initialBackground = ofColor::white;

	// fbo設定を統一
	ofFbo::Settings makeFboSettings() const;
};

}
