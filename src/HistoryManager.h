#pragma once

#include <vector>
#include <stdexcept>

namespace paintcore {

// 固定容量の環状バッファ

// 任意の履歴型をEntryに指定できるテンプレートクラス
// EntryにはHistoryActionを継承した履歴のクラスが入り、reset(), undo(context), redo(context)が必須
template<class Entry>
class HistoryManager {
public:
    explicit HistoryManager(int capacity) : entries(checkedCapacity(capacity)) {}

	// 共通の初期化処理をInitializeに指定
    // 各履歴枠に共通の初期化処理を実行
    template<class Initialize> void initializeEntries(Initialize initialize) {
        for (auto& entry : entries) initialize(entry);
    }

	// 新たな操作をするたびに、その時の履歴の登録先を返す
	// redoの初期化やインデックス管理
	Entry& push() {
		// 新たな操作を開始したためRedo履歴を破棄
		for (int i = 0; i < redoCount; ++i) {
			entries[(writeIndex + i) % capacity()].reset();
		}

		redoCount = 0;

		// 次の書き込み先を取得
		Entry & entry = entries[writeIndex];

		entry.reset();

		writeIndex = (writeIndex + 1) % capacity();

		if (undoCount < capacity()) {
			++undoCount;
		}

		return entry;
	}

	// 処理に必要な変数を持つクラスをContextに指定
    // 次の書き込み位置の一つ手前が直前の操作
	// 戻した位置を次のRedo位置にする
    template<class Context> void undo(Context& context) {
        if (!canUndo()) return;

        const int index = (writeIndex + capacity() - 1) % capacity();
        entries[index].undo(context);
        writeIndex = index;

        --undoCount;
        ++redoCount;
    }

    // Undoで移した書き込み位置の操作を再実行し、その位置を一つ進める。
    template<class Context> void redo(Context& context) {
        if (!canRedo()) return;

        entries[writeIndex].redo(context);
        writeIndex = (writeIndex + 1) % capacity();

        ++undoCount;
        --redoCount;
    }

    // 枠の数は保ったまま、すべての履歴をリセットする。
    void clear() {
        for (auto& entry : entries) entry.reset();
        writeIndex = undoCount = redoCount = 0;
    }

    bool canUndo() const { return undoCount > 0; }
    bool canRedo() const { return redoCount > 0; }

    int capacity() const { return static_cast<int>(entries.size()); }

private:

	// 履歴の容量が正当化確認してから処理につなげる
    static int checkedCapacity(int value) {
        if (value <= 0) throw std::invalid_argument("History capacity must be positive.");
        return value;
    }

    // 確定済みの履歴枠
	std::vector<Entry> entries;

    // 環状バッファの次の書き込み位置と、前後に移動可能な件数
    int writeIndex = 0, undoCount = 0, redoCount = 0;
};

}
