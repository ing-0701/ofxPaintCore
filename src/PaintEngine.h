#pragma once

#include "Brush.h"
#include "StrokeSampler.h"
#include "PaintLayer.h"
#include "PaintSettings.h"

#include <memory>
#include <cstddef>
#include <vector>

namespace paintcore {

	// sourceの内容をdestinationにコピー
	void copyFbo(ofFbo & source, ofFbo & destination);

// レイヤー画像の所有とストローク描画の低レベル処理を担当する。選択や履歴のルールはPaintSessionが持つ。
class PaintEngine {
public:
	// 補間点ごとに描くブラシスタンプ
	Brush brush;

	// プレビュー用と途中保存用のFBOを、キャンバスと同じ設定で用意
	void allocateStrokeBuffers(const ofFbo::Settings & settings);

	// 入力を受け始めるときに、対象レイヤーの現在の画像を途中保存用の土台にする。
	void beginStroke(const glm::vec2 & position, ofFbo & canvas, float spacingPx = 3.0f);
	void addStrokePoint(const glm::vec2 & position);

	// 土台に未保存の点を重ねてプレビューを更新する。確定時はその画像を対象レイヤーへコピーする。
	void drawStroke(const BrushSettings & settings);
	ofFbo & getStrokePreview();
	void commitStroke(ofFbo & canvas);

	// レイヤー一覧の並び順。レイヤーの固定IDから添字を引き直せる。
	const std::vector<std::unique_ptr<Layer>> & getLayers() const;

	int findLayerIndex(int layerId) const;
	Layer & getLayer(int layerId);

	// 挿入と取り出しは画像をコピーせず、レイヤーオブジェクトの所有権を移す。
	void insertLayerAt(int index, std::unique_ptr<Layer> layer);
	std::unique_ptr<Layer> takeLayerAt(int index);
	void moveLayer(int layerId, int destinationIndex);

	int setup(const PaintSettings & settings = PaintSettings {});

private:
	void clearStroke();

	// この数の未保存点がたまったら途中保存する
	std::size_t strokeChunkSize;

	// 入力を等間隔の位置へ変換する。pointsは途中保存以降の位置と、接続に必要な最後の点を保持する。
	// ↑このコメントは誤りです
	// pointsは未保存のスタンプ位置と、途中保存直後に残す描画済みの1点を保持する。曲線の補間状態はStrokeSamplerが管理する。
	StrokeSampler strokeSampler;
	std::vector<glm::vec2> points;

	// pointsのうち、描画を始める位置
	// 0：先頭から描く
	// 1：先頭は接続用の点なので、描かずに飛ばす
	// ↑このコメントは誤りです
	// 1：先頭は前回の途中保存で描画済みなので、再描画せずに飛ばす。
	std::size_t strokePointStartIndex = 0;

    // ストロークの識別ID
	// ブラシが回転しても毎描画で同じ回転になるようにする、ハッシュ値の元となる値
    std::uint64_t strokeId = 0;
	// 途中保存したときに、ストローク全体の各ポイントの通し番号が崩れてしまわないようにするためのオフセット
	std::uint64_t stampIndexOffset = 0;

	// 最新の部分が描かれる方
	ofFbo preFbo2D;
	// 描画前のキャンバス全体と、描画中の線の古い部分を保持
	ofFbo strokeCheckpointFbo;

	void drawPendingPoints(const BrushSettings & settings) const;
	bool needsCheckpoints() const;
	void checkpointSaved();
	// セッションの実画像を所有する。先頭に近い要素ほどレイヤー一覧では上、合成では手前。
	std::vector<std::unique_ptr<Layer>> layers;

	bool initialized = false;
};

}
