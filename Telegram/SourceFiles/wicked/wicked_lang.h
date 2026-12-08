/*
This file is part of WickedGram Desktop,
an open-source fork of Telegram Desktop.
*/
#pragma once

#include <QtCore/QString>

namespace Wicked {

[[nodiscard]] bool UseRussian();
[[nodiscard]] QString Tr(const QString &ru, const QString &en);

} // namespace Wicked
