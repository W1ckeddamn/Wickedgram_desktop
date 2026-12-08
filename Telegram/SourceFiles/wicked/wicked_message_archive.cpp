/*
This file is part of WickedGram Desktop,
an open-source fork of Telegram Desktop.
*/
#include "wicked/wicked_message_archive.h"

#include "base/flat_map.h"
#include "base/flat_set.h"
#include "base/unixtime.h"
#include "data/data_media_types.h"
#include "data/data_peer.h"
#include "history/history.h"
#include "history/history_item.h"
#include "main/main_session.h"
#include "settings.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>

namespace Wicked::Archive {
namespace {

using Key = std::pair<uint64, int64>;

struct AccountArchive {
	bool loaded = false;
	std::vector<Entry> entries;
	base::flat_set<Key> edited;
	base::flat_set<Key> deleted;
};

base::flat_map<uint64, AccountArchive> &Archives() {
	static auto result = base::flat_map<uint64, AccountArchive>();
	return result;
}

[[nodiscard]] QString Directory() {
	return cWorkingDir() + u"tdata/wickedgram_archive/"_q;
}

[[nodiscard]] QString PathFor(uint64 userId) {
	return Directory() + QString::number(userId) + u".jsonl"_q;
}

[[nodiscard]] QJsonObject Serialize(const Entry &entry) {
	auto result = QJsonObject();
	result.insert(
		u"kind"_q,
		(entry.kind == EntryKind::Edited) ? u"edit"_q : u"deleted"_q);
	result.insert(u"peer"_q, QString::number(entry.peerId));
	result.insert(u"msg"_q, QString::number(entry.messageId));
	result.insert(u"from"_q, entry.fromName);
	result.insert(u"date"_q, double(entry.date));
	result.insert(u"at"_q, double(entry.recordedAt));
	result.insert(u"text"_q, entry.text);
	if (!entry.media.isEmpty()) {
		result.insert(u"media"_q, entry.media);
	}
	return result;
}

[[nodiscard]] std::optional<Entry> Deserialize(const QJsonObject &object) {
	auto entry = Entry();
	const auto kind = object.value(u"kind"_q).toString();
	if (kind == u"edit"_q) {
		entry.kind = EntryKind::Edited;
	} else if (kind != u"deleted"_q) {
		return std::nullopt;
	}
	entry.peerId = object.value(u"peer"_q).toString().toULongLong();
	entry.messageId = object.value(u"msg"_q).toString().toLongLong();
	if (!entry.peerId || !entry.messageId) {
		return std::nullopt;
	}
	entry.fromName = object.value(u"from"_q).toString();
	entry.date = TimeId(object.value(u"date"_q).toDouble());
	entry.recordedAt = TimeId(object.value(u"at"_q).toDouble());
	entry.text = object.value(u"text"_q).toString();
	entry.media = object.value(u"media"_q).toString();
	return entry;
}

void Index(AccountArchive &archive, const Entry &entry) {
	const auto key = Key{ entry.peerId, entry.messageId };
	if (entry.kind == EntryKind::Edited) {
		archive.edited.emplace(key);
	} else {
		archive.deleted.emplace(key);
	}
}

AccountArchive &Load(uint64 userId) {
	auto &archive = Archives()[userId];
	if (archive.loaded) {
		return archive;
	}
	archive.loaded = true;
	auto file = QFile(PathFor(userId));
	if (!file.open(QIODevice::ReadOnly)) {
		return archive;
	}
	while (!file.atEnd()) {
		const auto line = file.readLine().trimmed();
		if (line.isEmpty()) {
			continue;
		}
		const auto document = QJsonDocument::fromJson(line);
		if (!document.isObject()) {
			continue;
		}
		if (auto entry = Deserialize(document.object())) {
			Index(archive, *entry);
			archive.entries.push_back(std::move(*entry));
		}
	}
	return archive;
}

void Append(uint64 userId, Entry entry) {
	auto &archive = Load(userId);
	QDir().mkpath(Directory());
	auto file = QFile(PathFor(userId));
	if (file.open(QIODevice::WriteOnly | QIODevice::Append)) {
		file.write(QJsonDocument(Serialize(entry)).toJson(
			QJsonDocument::Compact));
		file.write("\n");
	}
	Index(archive, entry);
	archive.entries.push_back(std::move(entry));
}

[[nodiscard]] Entry Prepare(not_null<HistoryItem*> item, EntryKind kind) {
	auto entry = Entry();
	entry.kind = kind;
	entry.peerId = item->history()->peer->id.value;
	entry.messageId = item->id.bare;
	entry.fromName = item->from()->name();
	entry.date = item->date();
	entry.recordedAt = base::unixtime::now();
	if (const auto media = item->media()) {
		entry.media = media->notificationText().text;
	}
	return entry;
}

[[nodiscard]] uint64 UserIdOf(not_null<HistoryItem*> item) {
	return item->history()->session().userId().bare;
}

} // namespace

void RecordDeleted(not_null<HistoryItem*> item) {
	if (!item->isRegular()) {
		return;
	}
	const auto userId = UserIdOf(item);
	const auto key = Key{ item->history()->peer->id.value, item->id.bare };
	if (Load(userId).deleted.contains(key)) {
		return;
	}
	auto entry = Prepare(item, EntryKind::Deleted);
	entry.text = item->originalText().text;
	Append(userId, std::move(entry));
}

void RecordEdit(not_null<HistoryItem*> item, const QString &previousText) {
	if (!item->isRegular() || previousText.isEmpty()) {
		return;
	}
	auto entry = Prepare(item, EntryKind::Edited);
	entry.text = previousText;
	entry.media.clear();
	Append(UserIdOf(item), std::move(entry));
}

bool HasEdits(not_null<HistoryItem*> item) {
	const auto key = Key{ item->history()->peer->id.value, item->id.bare };
	return Load(UserIdOf(item)).edited.contains(key);
}

std::vector<Entry> Edits(not_null<HistoryItem*> item) {
	const auto peerId = item->history()->peer->id.value;
	const auto messageId = int64(item->id.bare);
	auto result = std::vector<Entry>();
	for (const auto &entry : Load(UserIdOf(item)).entries) {
		if (entry.kind == EntryKind::Edited
			&& entry.peerId == peerId
			&& entry.messageId == messageId) {
			result.push_back(entry);
		}
	}
	return result;
}

std::vector<Entry> Deleted(not_null<PeerData*> peer) {
	const auto peerId = peer->id.value;
	auto result = std::vector<Entry>();
	for (const auto &entry : Load(peer->session().userId().bare).entries) {
		if (entry.kind == EntryKind::Deleted && entry.peerId == peerId) {
			result.push_back(entry);
		}
	}
	return result;
}

QString ArchivePath(not_null<Main::Session*> session) {
	return PathFor(session->userId().bare);
}

void Clear(not_null<Main::Session*> session) {
	const auto userId = session->userId().bare;
	QFile::remove(PathFor(userId));
	auto &archive = Archives()[userId];
	archive = AccountArchive();
	archive.loaded = true;
}

} // namespace Wicked::Archive
