#pragma once

#include "ofMain.h"

#include <cstddef>
#include <functional>
#include <vector>
#include <memory>

namespace paintcore {

// 設定値をキャンバス上の半径（px）へ変換
// 直径は設定値の50倍
float brushRadius(float strokeSize);

// 個々のブラシの設定
// 太さ、色、ペンか消しゴムか、消しゴムの透明度、ブラシの角度、ブラシの間隔
struct BrushSettings {

	float size = 0.1f;
	float eraserSize = 0.1f;
	ofColor color = ofColor::black;
	bool isPen = true;
	float eraserAlpha = 255.0f;

	// 角度の基準値と、その前後に振る最大角度を度数で指定
    float angleDegrees = 0.0f;
    float randomAngleDegrees = 0.0f;

	// 曲線上におけるスタンプの間隔
	float spacingPx = 3.0f;
};

// DetailedStamp(回転などをする複雑なブラシ)へ渡す1スタンプ分の情報
// IDと番号を使うと、独自の乱数や模様を再描画時にも再現できる
struct StampInfo {
    std::uint64_t strokeId;
    std::uint64_t index;
    glm::vec2 position;
    float radius;
    float angleDegrees;
};

// 計算されたストロークの座標に沿って、ブラシスタンプを配置
// 座標計算と、レイヤーへの確定は別のクラスが担当
class Brush {
public:
	// 引数(中心座標と半径)を受けて1個分のブラシスタンプを描く関数
	// ブラシの種類に応じて任意の関数が代入されて使われる
	using Stamp = std::function<void(const glm::vec2&, float)>;

	// 円ブラシで初期化
	Brush();

	// 任意のStampを登録する(DetailedStampではない)
	// 空ならデフォルトの円へ戻す
	void setStamp(Stamp newStamp);

    // 回転などを実現するためにStampInfoを引数とする、より複雑なStamp
    using DetailedStamp = std::function<void(const StampInfo&)>;

	// 任意のDetailedStampを登録する(Stampではない)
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
