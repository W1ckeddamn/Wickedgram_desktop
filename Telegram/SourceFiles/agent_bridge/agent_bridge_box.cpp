/*
This file is part of WickedGram Desktop,
an open-source fork of Telegram Desktop.
*/
#include "agent_bridge/agent_bridge_box.h"
#include "wicked/wicked_lang.h"

#include "agent_bridge/agent_settings.h"
#include "agent_bridge/agent_bridge.h"
#include "agent_bridge/agent_policy.h"
#include "lang/lang_keys.h"
#include "ui/widgets/checkbox.h"
#include "ui/widgets/labels.h"
#include "ui/widgets/buttons.h"
#include "ui/toast/toast.h"
#include "ui/vertical_list.h"
#include "styles/style_boxes.h"
#include "styles/style_layers.h"
#include "styles/style_settings.h"
#include "styles/agent_bridge/agent_bridge.style"

#include <QtGui/QGuiApplication>
#include <QtGui/QClipboard>

namespace Agent {

namespace {

using namespace AgentBridge;

void ShowProfilesList(not_null<Ui::GenericBox*> box, not_null<Policy*> policy) {
	box->setTitle(tr::lng_agent_bridge_profiles());
	
	const auto container = box->verticalLayout();
	
	const auto &profiles = policy->profiles();
	
	if (profiles.empty()) {
		box->addRow(
			object_ptr<Ui::FlatLabel>(
				box,
				tr::lng_agent_bridge_no_profiles(),
				st::boxLabel),
			st::agentProfilePadding);
	} else {
		for (const auto &profile : profiles) {
			const auto widget = container->add(
				object_ptr<Ui::RippleButton>(
					container,
					st::defaultRippleAnimation),
				st::agentProfilePadding);
			
			const auto inner = Ui::CreateChild<Ui::VerticalLayout>(widget);
			
			// Profile name
			inner->add(
				object_ptr<Ui::FlatLabel>(
					inner,
					rpl::single(profile.name),
					st::agentProfileNameStyle));
			
			// Account info
			const auto accountText = profile.enabled
				? (u"Account: "_q + profile.accountId + u" • "_q + tr::lng_agent_bridge_enabled(tr::now))
				: (u"Account: "_q + profile.accountId + u" • "_q + tr::lng_agent_bridge_disabled(tr::now));
			
			inner->add(
				object_ptr<Ui::FlatLabel>(
					inner,
					rpl::single(accountText),
					st::agentProfileAccountStyle));
			
			// Chats count
			const auto chatsText = u"Chats: "_q + QString::number(profile.allowedChats.size());
			inner->add(
				object_ptr<Ui::FlatLabel>(
					inner,
					rpl::single(chatsText),
					st::agentProfileChatsStyle));
			
			widget->setClickedCallback([=] {
				// TODO: Open profile editor
				Ui::Toast::Show(u"Profile editor coming soon"_q);
			});
			
			inner->resizeToWidth(widget->width());
			widget->heightValue(
			) | rpl::start_with_next([=](int height) {
				inner->resizeToWidth(widget->width());
				inner->moveToLeft(0, 0);
			}, widget->lifetime());
		}
	}
	
	box->addButton(tr::lng_agent_bridge_create_profile(), [=] {
		// TODO: Show profile creation dialog
		Ui::Toast::Show(u"Profile creation coming soon"_q);
	});
	
	box->addButton(tr::lng_close(), [=] {
		box->closeBox();
	});
}

} // namespace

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
