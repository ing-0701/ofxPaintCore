#include "PaintSettings.h"

#include <stdexcept>

namespace paintcore {

// ソフト全体の設定
// 縦横比、色形式、履歴キャパ、ストロークの途中保存の間隔、ブラシの配置間隔
// ↑このコメントは誤りです
// ここではキャンバスの幅・高さと色形式をFBOの設定へ変換する。履歴件数や途中保存間隔は別の処理で、配置間隔はBrushSettingsで扱う。
ofFbo::Settings PaintSettings::makeFboSettings() const {
	// GPUバッファを確保する前に、寸法が正かを検証する。
	if (width <= 0 || height <= 0) {
		throw std::invalid_argument(
			"Canvas width and height must be positive."
		);
	}

    ofFbo::Settings settings;
	settings.width = width;
	settings.height = height;
	settings.internalformat = internalFormat;

// ブラウザーのOpenGL ES相当の環境では矩形テクスチャではなく2Dテクスチャを使う。
#ifdef __EMSCRIPTEN__
	settings.textureTarget = GL_TEXTURE_2D;
#endif

	return settings;
}

}
