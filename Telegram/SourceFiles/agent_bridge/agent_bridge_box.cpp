/*
This file is part of WickedGram Desktop,
an open-source fork of Telegram Desktop.
*/
#include "agent_bridge/agent_bridge_box.h"
#include "wicked/wicked_lang.h"

#include "agent_bridge/agent_settings.h"
#include "agent_bridge/agent_bridge.h"
#include "lang/lang_keys.h"
#include "ui/widgets/checkbox.h"
#include "ui/widgets/labels.h"
#include "ui/widgets/buttons.h"
#include "ui/toast/toast.h"
#include "ui/vertical_list.h"
#include "styles/style_boxes.h"
#include "styles/style_layers.h"
#include "styles/style_settings.h"
#include "styles/style_agent_bridge.h"

#include <QtGui/QGuiApplication>
#include <QtGui/QClipboard>

namespace Agent {

void BridgeBox(not_null<Ui::GenericBox*> box) {
	box->setTitle(tr::lng_agent_bridge_title());

	auto &settings = GlobalSettings();

	const auto enabledCheckbox = box->addRow(
		object_ptr<Ui::Checkbox>(
			box,
			Wicked::Tr(u"Включить локальный мост управления ИИ-агентом"_q, u"Enable the local AI agent bridge"_q),
			settings.enabled()),
		st::settingsCheckboxPadding);

	enabledCheckbox->checkedChanges(
	) | rpl::on_next([=](bool checked) {
		GlobalSettings().setEnabled(checked);
	}, box->lifetime());

	const auto statusText = [=] {
		if (!GlobalSettings().enabled()) {
			return Wicked::Tr(u"Статус: отключен в настройках"_q, u"Status: disabled in settings"_q);
		} else if (Bridge::Instance().isRunning()) {
			return Wicked::Tr(u"Статус: активен (http://127.0.0.1:"_q, u"Status: running (http://127.0.0.1:"_q)
				+ QString::number(Bridge::Instance().port())
				+ u")"_q;
		} else {
			return Wicked::Tr(u"Статус: ошибка запуска сервера"_q, u"Status: server failed to start"_q);
		}
	};

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			statusText(),
			st::boxLabel),
		st::settingsCheckboxPadding);

	const auto descLabel = box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Локальный REST/SSE API сервер позволяет внешним ИИ-агентам (Claude, AutoGPT, Python скриптам) читать сообщения, отправлять ответы и автоматизировать действия."_q, u"A local REST/SSE API server lets external AI agents (Claude, AutoGPT, Python scripts) read messages, send replies and automate actions."_q),
			st::boxLabel),
		st::settingsCheckboxPadding);
	descLabel->setTextColorOverride(st::windowSubTextFg->c);

	// Profile management section
	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"⚠️ Управление профилями и права доступа:"_q, u"⚠️ Profiles and access permissions:"_q),
			st::boxLabel),
		st::settingsCheckboxPadding);

	const auto migrationLabel = box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Новая система профилей с детальными правами по чатам будет доступна после завершения Stage 1. Текущий токен продолжает работать в режиме совместимости."_q, u"Profiles with per-chat permissions will be available after Stage 1 is finished. The current token keeps working in compatibility mode."_q),
			st::boxLabel),
		st::settingsCheckboxPadding);
	migrationLabel->setTextColorOverride(st::windowSubTextFg->c);

	// Legacy token section (for compatibility)
	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Токен авторизации (Bearer):"_q, u"Authorization token (Bearer):"_q),
			st::boxLabel),
		st::settingsCheckboxPadding);

	const auto tokenLabel = box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			settings.token(),
			st::boxLabel),
		st::settingsCheckboxPadding);

	const auto copyBtn = box->addRow(
		object_ptr<Ui::RoundButton>(
			box,
			tr::lng_agent_bridge_copy_token(),
			st::defaultBoxButton),
		st::agentProfileButtonPadding);

	copyBtn->setClickedCallback([=] {
		QGuiApplication::clipboard()->setText(GlobalSettings().token());
		Ui::Toast::Show(Wicked::Tr(u"Токен скопирован в буфер обмена"_q, u"Token copied to clipboard"_q));
	});

	const auto regenBtn = box->addRow(
		object_ptr<Ui::RoundButton>(
			box,
			tr::lng_agent_bridge_rotate_token(),
			st::defaultBoxButton),
		st::agentProfileButtonPadding);

	regenBtn->setClickedCallback([=] {
		GlobalSettings().regenerateToken();
		tokenLabel->setText(GlobalSettings().token());
		Ui::Toast::Show(Wicked::Tr(u"Сгенерирован новый токен"_q, u"New token generated"_q));
	});

	box->addButton(tr::lng_close(), [=] {
		box->closeBox();
	});
}

} // namespace Agent
