#pragma once

namespace paintcore {

// 履歴の基底クラス
// 履歴が操作する対象をContextで指定
// UndoとRedoの具体的な動作は派生クラスに置く
template <class Context>
class HistoryAction {
public:
	virtual ~HistoryAction() = default;

	virtual void undo(Context & context) = 0;
	virtual void redo(Context & context) = 0;
};
}
