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

	// レイヤー1と作業用FBOを確保し、初期選択用にレイヤー1のIDを返す
	int setup(const PaintSettings & paintSettings = PaintSettings {});

	// プレビュー用と途中保存用のFBOを、キャンバスと同じ設定で用意
	void allocateStrokeBuffers(const ofFbo::Settings & settings);

	// ストロークIDを更新し、描画開始時点の画像を土台として保存
	void beginStroke(const glm::vec2 & position, ofFbo & canvas, float spacingPx = 3.0f);

	void addStrokePoint(const glm::vec2 & position);

	// 毎回同じ土台から未保存の点を描く
	void drawStroke(const BrushSettings & brushSettings);

	// 線の描画中に、その線も含めてレイヤーの画像を返す
	ofFbo & getStrokePreview();

	// 最後のプレビューをレイヤーの確定画像として保存し、点列を解放
	void commitStroke(ofFbo & canvas);

	// レイヤー一覧の並び順。レイヤーの固定IDから添字を引き直せる。
	const std::vector<std::unique_ptr<Layer>> & getLayers() const;

	// とあるIDのレイヤーの配列indexを取得
	int findLayerIndex(int layerId) const;

	// とあるIDのレイヤーの実体を取得
	Layer & getLayer(int layerId);

	// レイヤーの新規作成、undo/redo、レイヤーの並べ替え時に呼ばれる挿入処理
	void insertLayerAt(int index, std::unique_ptr<Layer> layer);

	// 画像を含むレイヤーの所有権を呼び出し元へ移す
	// これによってレイヤーのオブジェクト自体を履歴に残せる
	std::unique_ptr<Layer> takeLayerAt(int index);

	// レイヤーの配列内での移動
	void moveLayer(int layerId, int destinationIndex);

private:

	// この数の未保存点がたまったら途中保存する
	std::size_t strokeChunkSize;

	// 入力座標を補間し、指定間隔のスタンプ座標を生成する
	StrokeSampler strokeSampler;
	// まだ途中保存されていないスタンプの座標
	std::vector<glm::vec2> points;

    // ストロークの識別ID
	// ブラシが回転しても毎描画で同じ回転になるようにする、ハッシュ値の元となる値
    std::uint64_t strokeId = 0;

	// 現在のストロークで、すでに途中保存されたスタンプの総数
	// points内のインデックスに加算することでストローク全体の通し番号を求める
	std::uint64_t stampIndexOffset = 0;

	// 最新の部分が描かれる方
	ofFbo preFbo2D;

	// 描画前のキャンバス全体と、描画中の線の古い部分を保持
	ofFbo strokeCheckpointFbo;

	// ストロークの座標と通し番号をリセット
	void clearStroke();

	// 未保存のpointsに、各点の通し番号を渡してブラシを描画
	void drawPendingPoints(const BrushSettings & brushSettings) const;

	// 未保存のスタンプ数が指定数に達したら途中保存する
	bool needsCheckpoints() const;

	// 途中保存したスタンプ数を記録し、保存済みの座標を破棄する
	void checkpointSaved();

	// セッションの実画像を所有する。先頭に近い要素ほどレイヤー一覧では上、合成では手前。
	std::vector<std::unique_ptr<Layer>> layers;

	bool initialized = false;
};

}
