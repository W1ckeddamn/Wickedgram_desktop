/*
This file is part of WickedGram Desktop,
an open-source fork of Telegram Desktop.
*/
#pragma once

#include "base/basic_types.h"

#include <QtCore/QString>

#include <vector>

class HistoryItem;
class PeerData;

namespace Main {
class Session;
} // namespace Main

namespace Wicked::Archive {

enum class EntryKind {
	Deleted,
	Edited,
};

struct Entry {
	EntryKind kind = EntryKind::Deleted;
	uint64 peerId = 0;
	int64 messageId = 0;
	QString fromName;
	TimeId date = 0;
	TimeId recordedAt = 0;
	QString text;
	QString media;
};

void RecordDeleted(not_null<HistoryItem*> item);
void RecordEdit(not_null<HistoryItem*> item, const QString &previousText);

[[nodiscard]] bool HasEdits(not_null<HistoryItem*> item);
[[nodiscard]] std::vector<Entry> Edits(not_null<HistoryItem*> item);
[[nodiscard]] std::vector<Entry> Deleted(not_null<PeerData*> peer);

[[nodiscard]] QString ArchivePath(not_null<Main::Session*> session);
void Clear(not_null<Main::Session*> session);

} // namespace Wicked::Archive
