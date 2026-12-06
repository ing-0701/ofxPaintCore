#pragma once

#include "ofMain.h"
#include "PaintSettings.h"

#include <string>

namespace paintcore {

// 1枚のレイヤーの確定画像と表示設定。画素編集とは独立に表示状態を切り替えられる。
class Layer {
public:
	// 生成時に決まる固定ID。並べ替えで変わる配列添字や、表示名のnameと区別する。
	const int id;
	std::string name;
	// 合成に含めるかを示す。非表示にしても画像は保持される。
	bool visible = true;
	// 合成時だけに使う0〜1の係数。canvas内の画素アルファはそのまま。
	float opacity = 1.0f;
	// 背景色を含まない透明なレイヤー画像をGPUに保持する。描画途中のプレビューは別に管理する。
	ofFbo canvas;

	Layer(
		int layerId,
		const std::string & layerName,
		const PaintSettings & settings);

	Layer(
		int layerId,
		const std::string& layerName,
		int width,
		int height
	);
};

}
