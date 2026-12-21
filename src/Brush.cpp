#include "Brush.h"

#include <utility>

namespace paintcore {

// 設定値をキャンバス上の半径（px）へ変換
// 直径は設定値の50倍
float brushRadius(float strokeSize) {
	return strokeSize * 25.0f;
}

namespace {

// stampのデフォルト
// 円ブラシ
void drawCircleStamp(const glm::vec2& center, float radius) {
	ofDrawCircle(center.x, center.y, radius);
}

}

// 円ブラシで初期化
Brush::Brush()
	: stamp(drawCircleStamp) {
}

// Stampへ切り替えるため、先にDetailedStampの登録を解除
void Brush::setStamp(Stamp newStamp) {
    detailedStamp = {};
	if (newStamp) {
		stamp = std::move(newStamp);
	} else {
		stamp = drawCircleStamp;
	}
}

// DetailedStampのセット
void Brush::setDetailedStamp(DetailedStamp value) { detailedStamp = std::move(value); }

// DetailedStampに任意の画像のブラシをセット
void Brush::setImageStamp(std::shared_ptr<ofImage> image) {

	if (!image || !image->isAllocated()
		|| image->getWidth() <= 0.0f
		|| image->getHeight() <= 0.0f) {
		setStamp({});
		return;
	}

	setDetailedStamp(
		[image](const StampInfo & info) {

			// DetailedStampが登録された後に画像が解放・変更された場合に備える
			if (!image->isAllocated()
				|| image->getWidth() <= 0.0f
				|| image->getHeight() <= 0.0f) {
				return;
			}

			// 直径を横幅として、素材の縦横比から高さを出す(長方形の素材を引き伸ばさない)
			const float width = info.radius * 2.0f;
			const float height = width * image->getHeight() / image->getWidth();

			ofPushMatrix();
			// スタンプ中心をローカル原点にして回転する。矩形自体は原点を中心に配置する。
			ofTranslate(info.position.x, info.position.y);
			ofRotateDeg(info.angleDegrees);

			image->draw(
				-width * 0.5f,
				-height * 0.5f,
				width,
				height);

			ofPopMatrix();
		});
}

// 設定されている色・太さ・不透明度でpointsに沿ってブラシを描画
void Brush::draw(
	const std::vector<glm::vec2>& points,
	std::size_t firstPoint,
	const BrushSettings& settings, std::uint64_t strokeId, std::uint64_t indexOffset) const {
	// ペンは通常の上書き合成。入力の色にアルファを掛けて格納し、既存の色とアルファを残りの割合だけ保持する。
	if (settings.isPen) {
		ofSetColor(settings.color);
		glBlendFuncSeparate(
			GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA,
			GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
	} else {
		// 消しゴムは新しい色を加えず、既存画素のRGBとアルファを同じ比率で減らす。
		ofSetColor(255, 255, 255, settings.eraserAlpha);
		glBlendFuncSeparate(
			GL_ZERO, GL_ONE_MINUS_SRC_ALPHA,
			GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
	}
	const float strokeSize = settings.isPen ? settings.size : settings.eraserSize;

	const float radius = brushRadius(strokeSize);

	for (std::size_t i = firstPoint; i < points.size(); i++) {
        if (detailedStamp) {
            // Stable hash: the same stamp keeps the same angle on every preview redraw.
            std::uint64_t hash = (strokeId * 0x9e3779b97f4a7c15ULL) ^ (indexOffset + i);
            hash ^= hash >> 30; hash *= 0xbf58476d1ce4e5b9ULL;
            hash ^= hash >> 27; hash *= 0x94d049bb133111ebULL;
            hash ^= hash >> 31;
            // ハッシュの下位24ビットを0〜1へ変換し、次の行で基準角の前後に等幅で割り当てる。
            const float random = static_cast<float>(hash & 0xffffff) / 16777215.0f;
            const float angle = settings.angleDegrees + (random * 2.0f - 1.0f) * settings.randomAngleDegrees;
            detailedStamp({strokeId, indexOffset + i, points[i], radius, angle});
        } else {
            stamp(points[i], radius);
        }
	}

}

}
