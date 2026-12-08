/*
This file is part of WickedGram Desktop,
an open-source fork of Telegram Desktop.
*/
#include "wicked/wicked_lang.h"

#include "lang/lang_instance.h"

namespace Wicked {
namespace {

[[nodiscard]] bool IsRussianId(const QString &id) {
	return id.startsWith(u"ru"_q, Qt::CaseInsensitive);
}

} // namespace

bool UseRussian() {
	const auto &instance = Lang::GetInstance();
	return IsRussianId(instance.id()) || IsRussianId(instance.baseId());
}

QString Tr(const QString &ru, const QString &en) {
	return UseRussian() ? ru : en;
}

} // namespace Wicked
