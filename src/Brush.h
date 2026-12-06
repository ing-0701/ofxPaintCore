#pragma once

#include "ofMain.h"

#include <cstddef>
#include <functional>
#include <vector>
#include <memory>

namespace paintcore {
// 設定値をキャンバス上の半径（ピクセル）へ変換する。直径は設定値の50倍。
float brushRadius(float strokeSize);

// 個々のブラシの設定
// 太さ、色、ペンか消しゴムか、消しゴムの透明度、ブラシの角度、ブラシの間隔
struct BrushSettings {
	// ペンと消しゴムは別々の太さを保持するため、モードを切り替えてももう一方の設定が残る。
	float size = 0.1f;
	float eraserSize = 0.1f;
	// RGBがペンの色、Aがペンの不透明度。消しゴムの不透明度はeraserAlphaで指定する。
	ofColor color = ofColor::black;
	bool isPen = true;
	float eraserAlpha = 255.0f;
    // 角度の基準値と、その前後に振る最大角度を度数で指定する。
    float angleDegrees = 0.0f;
    float randomAngleDegrees = 0.0f;
	// 曲線上で隣のスタンプまで進む距離。ペンの太さとは別の設定。
	float spacingPx = 3.0f;
};

// 詳細ブラシへ渡す1スタンプ分の情報。IDと番号を使うと、独自の乱数や模様を再描画時にも再現できる。
struct StampInfo {
    std::uint64_t strokeId;
    std::uint64_t index;
    glm::vec2 position;
    float radius;
    float angleDegrees;
};

// 与えられた点列を、同じ設定のブラシ跡として描く。点の配置と、レイヤーへの確定は別のクラスが担当する。
class Brush {
public:
	// 1個分のブラシ跡を描く関数。引数は中心座標と半径。
	// ブラシの種類に応じて任意の関数が代入されて使われる
	using Stamp = std::function<void(const glm::vec2&, float)>;

	// 円ブラシで初期化
	Brush();
	// 中心と半径だけを受け取る描画関数を登録する。空なら既定の円へ戻す。
	void setStamp(Stamp newStamp);
    // 角度などを利用するブラシには、StampInfo全体を受け取るコールバックを使う。
    using DetailedStamp = std::function<void(const StampInfo&)>;
    void setDetailedStamp(DetailedStamp newStamp);
	// 画像の縦横比を保持して描画する。
	// 描画幅はブラシの直径、高さは画像の縦横比から求める。
	// 画像の寿命はshared_ptrで保持する。
	void setImageStamp(std::shared_ptr<ofImage> image);

	// 設定されている色・太さ・不透明度でpointsに沿ってブラシを描画
	void draw(
		const std::vector<glm::vec2> & points,
		// 点列の途中から描く場合の開始位置。indexOffsetは分割描画前のストローク内での番号を再現するために使う。
		std::size_t firstPoint,
		const BrushSettings & settings,
        std::uint64_t strokeId = 0,
        std::uint64_t indexOffset = 0) const;

private:
	// 簡易ブラシと詳細ブラシを保持する。詳細ブラシが登録されている間はそちらが優先される。
	Stamp stamp;
    DetailedStamp detailedStamp;
};

}
