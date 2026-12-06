#pragma once
#include "ofMain.h"
#include "PaintEditor.h"

// 標準のPaintEditorだけを配置する最小のサンプル。アプリ側で描画や履歴の仕組みを重複実装する必要はない。
class BasicPaintApp : public ofBaseApp {
public:
    // 引数なしのsetupを使うため、キャンバスとUIはアドオンの既定設定になる。
    paintcoreui::PaintEditor editor;
    void setup() override { ofLogToConsole(); editor.setup(); }
    // ウィンドウ全体の下地を消去し、ペイントUIとキャンバスを描画する。
    void draw() override { ofBackground(40); editor.draw(); }
    // ウィンドウ座標とボタン番号をそのままエディターへ渡す。選択やストロークの開始・終了はエディターが判断する。
    void mousePressed(int x, int y, int b) override { editor.mousePressed(x,y,b); }
    void mouseDragged(int x, int y, int b) override { editor.mouseDragged(x,y,b); }
    void mouseReleased(int x, int y, int b) override { editor.mouseReleased(x,y,b); }
    // レイヤー一覧のスクロールには縦方向の量だけを使う。
    void mouseScrolled(int x, int y, float sx, float sy) override {
        editor.mouseScrolled(sy);
    }
    // Undo・Redoなど標準UIのショートカットを使えるよう入力を中継する。
    void keyPressed(int key) override { editor.keyPressed(key); }
};
