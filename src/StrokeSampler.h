#pragma once

#include <glm/vec2.hpp>
#include <vector>

namespace paintcore {

// イベントで届く不規則な位置を曲線でつなぎ、一定の距離ごとのスタンプ位置を作る。
class StrokeSampler {
public:
	// 前のストロークの距離を持ち越さず、押した位置を最初の点としてpointsに追加する。
	void beginStroke(
		const glm::vec2 & position,
		std::vector<glm::vec2> & points,
		float spacingPx = 3.0f);

	// ドラッグで届いた入力座標を追加する
	void addStrokePoint(
		const glm::vec2 & position,
		std::vector<glm::vec2> & points);

private:
	// 2次ベジェ曲線を細かくたどる
	void appendQuadratic(
		const glm::vec2 & start,
		const glm::vec2 & control,
		const glm::vec2 & end,
		std::vector<glm::vec2> & points);

	// 曲線をたどった距離に応じて、描画点を追加する
	void appendPathSample(
		const glm::vec2 & position,
		std::vector<glm::vec2> & points);

	// 直前に届いた、補間前の入力座標
	glm::vec2 previousInputPoint { 0.0f, 0.0f };
	// 次のベジェ曲線の始点
	glm::vec2 curveStartPoint { 0.0f, 0.0f };
	// 曲線を細かくたどる際の直前の座標
	glm::vec2 previousPathSample { 0.0f, 0.0f };
	// 最後にブラシを置いてから進んだ距離
	float distanceSinceStamp = 0.0f;
	// ブラシの間隔
	float spacing = 3.0f;
};

}
