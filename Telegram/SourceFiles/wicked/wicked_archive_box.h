/*
This file is part of WickedGram Desktop,
an open-source fork of Telegram Desktop.
*/
#pragma once

#include "base/basic_types.h"

class HistoryItem;
class PeerData;

namespace Ui {
class PopupMenu;
class Show;
} // namespace Ui

namespace Wicked {

void ShowEditHistoryBox(
	std::shared_ptr<Ui::Show> show,
	not_null<HistoryItem*> item);
void ShowDeletedMessagesBox(
	std::shared_ptr<Ui::Show> show,
	not_null<PeerData*> peer);

void AddEditHistoryAction(
	not_null<Ui::PopupMenu*> menu,
	not_null<HistoryItem*> item,
	std::shared_ptr<Ui::Show> show);

} // namespace Wicked
