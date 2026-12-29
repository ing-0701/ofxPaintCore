#pragma once

#include "ofMain.h"
#include "PaintSettings.h"

#include <string>

namespace paintcore {

class Layer {
public:
	// 生成時に決まる固定ID(並び順インデックスとは別物)
	const int id;

	std::string name;

	bool visible = true;

	float opacity = 1.0f;
	
	ofFbo canvas;

	Layer(
		int layerId,
		const std::string & layerName,
		const PaintSettings & paintSettings);
};

}
