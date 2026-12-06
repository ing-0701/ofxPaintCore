#pragma once

#include "ofMain.h"
#include "PaintSettings.h"

#include <string>

namespace paintcore {

class Layer {
public:
	const int id;
	std::string name;
	bool visible = true;
	float opacity = 1.0f;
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
