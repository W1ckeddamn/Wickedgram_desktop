/*
This file is part of WickedGram Desktop,
an open-source fork of Telegram Desktop.
*/
#include "wicked/wicked_archive_box.h"

#include "wicked/wicked_lang.h"
#include "wicked/wicked_message_archive.h"
#include "base/unixtime.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "history/history.h"
#include "history/history_item.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "ui/boxes/confirm_box.h"
#include "ui/layers/generic_box.h"
#include "ui/layers/show.h"
#include "ui/widgets/labels.h"
#include "ui/widgets/popup_menu.h"
#include "styles/style_boxes.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"

namespace Wicked {
namespace {

constexpr auto kMaxDeletedShown = 500;

[[nodiscard]] QString FormatTime(TimeId time) {
	return time
		? langDateTimeFull(base::unixtime::parse(time))
		: QString();
}

void AddEntryRow(
		not_null<Ui::GenericBox*> box,
		const QString &header,
		const QString &body) {
	box->addRow(
		object_ptr<Ui::FlatLabel>(box, header, st::boxDividerLabel),
		st::boxRowPadding);
	const auto label = box->addRow(
		object_ptr<Ui::FlatLabel>(box, body, st::boxLabel),
		st::boxRowPadding);
	label->setSelectable(true);
	box->addSkip(st::boxLittleSkip);
}

[[nodiscard]] QString EntryBody(const Archive::Entry &entry) {
	if (entry.media.isEmpty()) {
		return entry.text;
	} else if (entry.text.isEmpty() || entry.media.contains(entry.text)) {
		return u"["_q + entry.media + u"]"_q;
	}
	return u"["_q + entry.media + u"]\n"_q + entry.text;
}

} // namespace

void ShowEditHistoryBox(
		std::shared_ptr<Ui::Show> show,
		not_null<HistoryItem*> item) {
	const auto versions = Archive::Edits(item);
	const auto current = item->originalText().text;
	show->showBox(Box([=](not_null<Ui::GenericBox*> box) {
		box->setTitle(rpl::single(Tr(u"История изменений"_q, u"Edit history"_q)));
		box->setWidth(st::boxWideWidth);
		for (const auto &version : versions) {
			AddEntryRow(
				box,
				Tr(u"Версия до "_q, u"Version before "_q)
					+ FormatTime(version.recordedAt),
				version.text);
		}
		AddEntryRow(
			box,
			Tr(u"Текущая версия"_q, u"Current version"_q),
			current);
		box->addButton(tr::lng_close(), [=] { box->closeBox(); });
	}));
}

void ShowDeletedMessagesBox(
		std::shared_ptr<Ui::Show> show,
		not_null<PeerData*> peer) {
	auto entries = Archive::Deleted(peer);
	const auto weak = base::make_weak(&peer->session());
	show->showBox(Box([=](not_null<Ui::GenericBox*> box) {
		box->setTitle(rpl::single(
			Tr(u"Удалённые сообщения"_q, u"Deleted messages"_q)));
		box->setWidth(st::boxWideWidth);
		if (entries.empty()) {
			box->addRow(object_ptr<Ui::FlatLabel>(
				box,
				Tr(
					u"В этом чате пока нет сохранённых удалённых сообщений."_q,
					u"No deleted messages were saved in this chat yet."_q),
				st::boxLabel));
		}
		const auto from = std::max(
			int(entries.size()) - kMaxDeletedShown,
			0);
		for (auto i = int(entries.size()) - 1; i >= from; --i) {
			const auto &entry = entries[i];
			AddEntryRow(
				box,
				entry.fromName
					+ u" · "_q
					+ FormatTime(entry.date)
					+ Tr(u" · удалено "_q, u" · deleted "_q)
					+ FormatTime(entry.recordedAt),
				EntryBody(entry));
		}
		box->addButton(tr::lng_close(), [=] { box->closeBox(); });
		if (!entries.empty()) {
			box->addLeftButton(
				rpl::single(Tr(u"Очистить архив"_q, u"Clear archive"_q)),
				[=] {
					box->uiShow()->showBox(Ui::MakeConfirmBox({
						.text = Tr(
							u"Удалить сохранённые удалённые сообщения и историю правок всех чатов этого аккаунта?"_q,
							u"Delete saved deleted messages and edit history of all chats in this account?"_q),
						.confirmed = [=](Fn<void()> close) {
							if (const auto session = weak.get()) {
								Archive::Clear(session);
							}
							close();
							box->closeBox();
						},
						.confirmText = tr::lng_box_delete(),
						.confirmStyle = &st::attentionBoxButton,
					}));
				});
		}
	}));
}

void AddEditHistoryAction(
		not_null<Ui::PopupMenu*> menu,
		not_null<HistoryItem*> item,
		std::shared_ptr<Ui::Show> show) {
	if (!Archive::HasEdits(item)) {
		return;
	}
	const auto itemId = item->fullId();
	const auto session = &item->history()->session();
	menu->addAction(Tr(u"История изменений"_q, u"Edit history"_q), [=] {
		if (const auto item = session->data().message(itemId)) {
			ShowEditHistoryBox(show, item);
		}
	}, &st::menuIconEdit);
}

} // namespace Wicked
