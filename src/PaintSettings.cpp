#include "PaintSettings.h"

#include <stdexcept>

namespace paintcore {

// fbo設定
ofFbo::Settings PaintSettings::makeFboSettings() const {

	// GPUバッファを確保する前に、寸法が正かを検証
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
