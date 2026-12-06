#pragma once

#include <vector>
#include <stdexcept>
#include <utility>

namespace paintcore {
// Capacity is a default, not a requirement for the caller to use a fixed history size.
// 固定容量の環状バッファ。実際に操作を戻す処理は各Entryに委ね、順序と件数だけをここで管理する。
template<class Entry, int Capacity = 20>
class HistoryManager {
public:
    explicit HistoryManager(int capacity = Capacity) : entries(checkedCapacity(capacity)) {}
    // 各履歴枠と未確定枠に共通の初期化を実行する。画像を扱う場合はここで必要なFBOを確保できる。
    template<class Initialize> void initializeEntries(Initialize initialize) {
        for (auto& entry : entries) initialize(entry);
        initialize(pending);
    }
    // 新しい操作用の未確定枠を用意する。この時点では既存のRedoを破棄しない。
    Entry& prepare() {
        pending.reset();
        preparing = true;
        return pending;
    }
    // 未確定の操作だけを取り消し、Undo・Redoの位置を保つ。
    void cancel() { pending.reset(); preparing = false; }
    // 未確定枠を次の書き込み位置と交換して確定する。満杯ならその位置の古いデータを再利用する。
    void finish() {
        if (!preparing) throw std::logic_error("No pending history entry.");
        // Only a successful operation invalidates Redo.
        for (int i = 0; i < redoCount; ++i)
            entries[(writeIndex + i) % capacity()].reset();
        entries[writeIndex].reset();
        using std::swap;
        swap(entries[writeIndex], pending);
        pending.reset();
        preparing = false;
        redoCount = 0;
        writeIndex = (writeIndex + 1) % capacity();
        if (undoCount < capacity()) ++undoCount;
    }
    // 次の書き込み位置の一つ手前が直前の操作。戻した位置を次のRedo位置にする。
    template<class Context> void undo(Context& context) {
        if (!canUndo() || preparing) return;
        const int index = (writeIndex + capacity() - 1) % capacity();
        entries[index].undo(context);
        writeIndex = index;
        --undoCount;
        ++redoCount;
    }
    // Undoで移した書き込み位置の操作を再実行し、その位置を一つ進める。
    template<class Context> void redo(Context& context) {
        if (!canRedo() || preparing) return;
        entries[writeIndex].redo(context);
        writeIndex = (writeIndex + 1) % capacity();
        ++undoCount;
        --redoCount;
    }
    // 枠の数は保ったまま、すべての履歴と未確定の操作をリセットする。
    void clear() {
        for (auto& entry : entries) entry.reset();
        cancel();
        writeIndex = undoCount = redoCount = 0;
    }
    bool canUndo() const { return undoCount > 0; }
    bool canRedo() const { return redoCount > 0; }
    int capacity() const { return static_cast<int>(entries.size()); }
private:
    static int checkedCapacity(int value) {
        if (value <= 0) throw std::invalid_argument("History capacity must be positive.");
        return value;
    }
    // 確定済みの履歴枠。pendingは確定前の操作を組み立てるための別枠。
    std::vector<Entry> entries;
    Entry pending;
    // prepareしてからfinishかcancelするまで真。未確定の操作の途中でUndo・Redoしないために使う。
    bool preparing = false;
    // 環状バッファの次の書き込み位置と、前後に移動可能な件数。
    int writeIndex = 0, undoCount = 0, redoCount = 0;
};
}
