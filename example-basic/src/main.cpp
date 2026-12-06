#include "ofApp.h"
// 標準UIのサンプルを起動する。ウィンドウを用意してから、PaintEditorを持つアプリを実行する。
int main() {
    ofSetupOpenGL(1360, 850, OF_WINDOW);
    ofRunApp(std::make_shared<BasicPaintApp>());
}
