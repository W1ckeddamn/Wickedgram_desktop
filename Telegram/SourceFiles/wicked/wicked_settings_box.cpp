/*
This file is part of WickedGram Desktop,
an open-source fork of Telegram Desktop.
*/
#include "wicked/wicked_settings_box.h"
#include "wicked/wicked_lang.h"

#include "wicked/wicked_config.h"
#include "wicked/wicked_vault.h"
#include "wicked/wicked_backup.h"
#include "wicked/wicked_network_boost.h"
#include "base/timer.h"
#include "core/click_handler_types.h"
#include "core/update_checker.h"
#include "core/application.h"
#include "lang/lang_keys.h"
#include "settings/settings_common.h"
#include "ui/boxes/confirm_box.h"
#include "ui/boxes/single_choice_box.h"
#include "ui/widgets/checkbox.h"
#include "ui/widgets/labels.h"
#include "ui/widgets/buttons.h"
#include "ui/toast/toast.h"
#include "ui/layers/generic_box.h"
#include "ui/wrap/slide_wrap.h"
#include "ui/wrap/vertical_layout.h"
#include "styles/style_boxes.h"
#include "styles/style_layers.h"
#include "styles/style_settings.h"
#include "styles/style_menu_icons.h"

#include <QtCore/QDir>
#include <QtCore/QPointer>

namespace Wicked {

namespace {

void AddDescription(not_null<Ui::GenericBox*> box, const QString &text) {
	box->addRow(
		object_ptr<Ui::FlatLabel>(box, text, st::boxDividerLabel),
		st::settingsCheckboxPadding);
}

void AddHeading(not_null<Ui::GenericBox*> box, const QString &text) {
	box->addSkip(st::defaultSubsectionTitlePadding.top());
	box->addRow(
		object_ptr<Ui::FlatLabel>(box, text, st::defaultSubsectionTitle),
		st::defaultSubsectionTitlePadding);
}

void PrepareSection(not_null<Ui::GenericBox*> box, const QString &title) {
	box->setTitle(title);
	box->setWidth(st::boxWideWidth);
	box->addButton(rpl::single(Wicked::Tr(u"Назад"_q, u"Back"_q)), [=] {
		box->closeBox();
	});
}

void AddToggle(
		not_null<Ui::GenericBox*> box,
		const QString &text,
		rpl::producer<bool> value,
		Fn<void(bool)> save) {
	const auto button = box->addRow(
		object_ptr<Ui::SettingsButton>(
			box,
			rpl::single(text),
			st::settingsButtonNoIcon),
		QMargins());
	button->toggleOn(std::move(value));
	button->toggledChanges() | rpl::on_next(std::move(save), button->lifetime());
}

void AddLayoutToggle(
		not_null<Ui::VerticalLayout*> container,
		const QString &text,
		rpl::producer<bool> value,
		Fn<void(bool)> save) {
	const auto button = container->add(
		object_ptr<Ui::SettingsButton>(
			container,
			rpl::single(text),
			st::settingsButtonNoIcon));
	button->toggleOn(std::move(value));
	button->toggledChanges() | rpl::on_next(std::move(save), button->lifetime());
}

void AddGhostOptions(not_null<Ui::GenericBox*> box) {
	const auto wrap = box->addRow(
		object_ptr<Ui::SlideWrap<Ui::VerticalLayout>>(
			box,
			object_ptr<Ui::VerticalLayout>(box)),
		QMargins());
	const auto inner = wrap->entity();
	AddLayoutToggle(
		inner,
		Wicked::Tr(u"Скрывать онлайн-статус"_q, u"Hide online status"_q),
		Config::GhostHideOnlineValue(),
		Config::SetGhostHideOnline);
	AddLayoutToggle(
		inner,
		Wicked::Tr(u"Не отправлять прочтение сообщений"_q, u"Don't send read receipts"_q),
		Config::GhostNoReadValue(),
		Config::SetGhostNoRead);
	AddLayoutToggle(
		inner,
		Wicked::Tr(u"Не отмечать просмотр историй"_q, u"Don't mark stories as viewed"_q),
		Config::GhostNoStoriesValue(),
		Config::SetGhostNoStories);
	AddLayoutToggle(
		inner,
		Wicked::Tr(u"Не отправлять статус набора"_q, u"Don't send typing status"_q),
		Config::GhostNoTypingValue(),
		Config::SetGhostNoTyping);
	AddLayoutToggle(
		inner,
		Wicked::Tr(u"Читать чат при отправке сообщения"_q, u"Read the chat when you send a message"_q),
		Config::GhostReadOnSendValue(),
		Config::SetGhostReadOnSend);
	inner->add(
		object_ptr<Ui::FlatLabel>(
			inner,
			Wicked::Tr(u"Отправив сообщение, вы отметите чат прочитанным: собеседник всё равно увидит ваш ответ."_q, u"Sending a message marks the chat as read: the other side sees your reply anyway."_q),
			st::boxDividerLabel),
		st::settingsCheckboxPadding);
	wrap->toggleOn(Config::GhostModeValue());
	wrap->finishAnimating();
}

void AddValueChoice(
		not_null<Ui::GenericBox*> box,
		const QString &title,
		const QString &unit,
		const std::vector<int> &values,
		rpl::producer<int> value,
		Fn<int()> current,
		Fn<void(int)> save) {
	const auto format = [=](int number) {
		return number ? QString::number(number) + ' ' + unit : Wicked::Tr(u"Без ограничений"_q, u"Unlimited"_q);
	};
	const auto button = box->addRow(
		object_ptr<Ui::SettingsButton>(box,
			std::move(value) | rpl::map([=](int number) {
				return title + u" · "_q + format(number);
			}), st::settingsButtonNoIcon),
		QMargins());
	button->setClickedCallback([=] {
		box->getDelegate()->show(Box([=](not_null<Ui::GenericBox*> choice) {
			auto labels = std::vector<QString>();
			auto selected = 0;
			for (auto i = 0; i < int(values.size()); ++i) {
				labels.push_back(format(values[i]));
				if (values[i] == current()) {
					selected = i;
				}
			}
			SingleChoiceBox(choice, {
				.title = rpl::single(title),
				.options = labels,
				.initialSelection = selected,
				.callback = [=](int index) { save(values[index]); },
			});
		}));
	});
}

void PrivacyBox(not_null<Ui::GenericBox*> box) {
	PrepareSection(box, Wicked::Tr(u"Приватность и защита"_q, u"Privacy and protection"_q));

	AddHeading(box, Wicked::Tr(u"Сообщения"_q, u"Messages"_q));

	AddToggle(
		box,
		Wicked::Tr(u"Подтверждать исходящие звонки"_q, u"Confirm outgoing calls"_q),
		Config::ConfirmCallsValue(),
		Config::SetConfirmCalls);
	AddDescription(box, Wicked::Tr(u"Перед голосовым или видеозвонком потребуется подтверждение в окне звонка."_q, u"Voice and video calls need a confirmation in the call window first."_q));

	// Toggle: Bypass Content Protection
	AddToggle(
		box,
		Wicked::Tr(u"Обход защиты контента"_q, u"Bypass content protection"_q),
		Config::BypassContentProtectionValue(),
		Config::SetBypassContentProtection);

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Разрешает копирование текста, пересылку сообщений и сохранение любых медиафайлов из каналов и чатов с ограниченным доступом."_q, u"Allows copying text, forwarding messages and saving any media from restricted channels and chats."_q),
			st::boxDividerLabel),
		st::settingsCheckboxPadding);

	// Toggle: Ghost Mode
	AddToggle(
		box,
		Wicked::Tr(u"Режим невидимки"_q, u"Ghost mode"_q),
		Config::GhostModeValue(),
		Config::SetGhostMode);

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Скрывает онлайн, прочтение сообщений, голосовых и историй. Быстро переключается из главного меню."_q, u"Hides your online status and reading of messages, voice messages and stories. Toggle it quickly from the main menu."_q),
			st::boxDividerLabel),
		st::settingsCheckboxPadding);
	AddGhostOptions(box);

	// Toggle: Stealth Typing
	AddToggle(
		box,
		Wicked::Tr(u"Скрывать статус набора"_q, u"Hide typing status"_q),
		Config::StealthTypingValue(),
		Config::SetStealthTyping);

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Не отправляет собеседникам статус «печатает...» или запись голосовых сообщений."_q, u"Doesn't send \"typing...\" or voice recording status to others."_q),
			st::boxDividerLabel),
		st::settingsCheckboxPadding);

	// Toggle: Anti-Delete
	AddToggle(
		box,
		Wicked::Tr(u"Анти-удаление сообщений"_q, u"Keep deleted messages"_q),
		Config::AntiDeleteMessagesValue(),
		Config::SetAntiDeleteMessages);

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Сохраняет удалённые собеседником сообщения: до перезапуска они остаются в чате с меткой 🗑, а после — доступны в меню чата «Удалённые сообщения». Архив хранится на диске без шифрования."_q, u"Keeps messages others delete: until restart they stay in the chat marked with 🗑, afterwards they are in \"Deleted messages\" in the chat menu. The archive is stored on disk unencrypted."_q),
			st::boxDividerLabel),
		st::settingsCheckboxPadding);

	// Toggle: Edit History
	AddToggle(
		box,
		Wicked::Tr(u"История редактирования"_q, u"Edit history"_q),
		Config::SaveEditHistoryValue(),
		Config::SetSaveEditHistory);

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Сохраняет прежние версии сообщений после правок собеседника. Посмотреть их можно через «История изменений» в контекстном меню сообщения."_q, u"Keeps earlier versions of messages others edit. See them with \"Edit history\" in the message context menu."_q),
			st::boxDividerLabel),
		st::settingsCheckboxPadding);

	AddHeading(box, Wicked::Tr(u"Для трансляций"_q, u"Streaming"_q));

	// Streamer Mode
	AddToggle(
		box,
		Wicked::Tr(u"Режим стримера"_q, u"Streamer mode"_q),
		Config::StreamerModeValue(),
		Config::SetStreamerMode);

	AddToggle(
		box,
		Wicked::Tr(u"Скрывать другие аккаунты"_q, u"Hide other accounts"_q),
		Config::StreamerHideOtherAccountsValue(),
		Config::SetStreamerHideOtherAccounts);

	AddToggle(
		box,
		Wicked::Tr(u"Скрывать номера телефонов"_q, u"Hide phone numbers"_q),
		Config::StreamerHidePhoneNumbersValue(),
		Config::SetStreamerHidePhoneNumbers);

	AddToggle(box, Wicked::Tr(u"Маскировать названия в списке чатов"_q, u"Mask names in the chat list"_q),
		Config::StreamerHideDialogNamesValue(), Config::SetStreamerHideDialogNames);

	AddToggle(box, Wicked::Tr(u"Скрывать аватары в списке чатов"_q, u"Hide avatars in the chat list"_q),
		Config::StreamerHideDialogAvatarsValue(), Config::SetStreamerHideDialogAvatars);

	AddToggle(box, Wicked::Tr(u"Скрывать превью и черновики"_q, u"Hide previews and drafts"_q),
		Config::StreamerHideDialogMessagesValue(), Config::SetStreamerHideDialogMessages);

	AddToggle(box, Wicked::Tr(u"Скрывать данные уведомлений"_q, u"Hide notification details"_q),
		Config::StreamerHideNotificationPreviewValue(), Config::SetStreamerHideNotificationPreview);

	AddDescription(box, Wicked::Tr(u"Маскировка списка чатов не скрывает содержимое открытой переписки, профиля и результатов поиска сообщений. Перед трансляцией проверьте показанный экран."_q, u"Chat list masking does not hide an opened chat, a profile or message search results. Check what is on screen before streaming."_q));

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Маскирует телефонные номера и скрывает дополнительные аккаунты от случайного показа во время трансляции экрана."_q, u"Masks phone numbers and hides other accounts so they are not shown by accident while streaming."_q),
			st::boxDividerLabel),
		st::settingsCheckboxPadding);
}

void InterfaceBox(not_null<Ui::GenericBox*> box) {
	PrepareSection(box, Wicked::Tr(u"Интерфейс и удобство"_q, u"Interface and convenience"_q));

	AddHeading(box, Wicked::Tr(u"Ссылки"_q, u"Links"_q));

	// Toggle: Social Link Fixer
	AddToggle(
		box,
		Wicked::Tr(u"Автоисправление ссылок соцсетей"_q, u"Fix social media links"_q),
		Config::SocialLinkFixerValue(),
		Config::SetSocialLinkFixer);

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Автоматически заменяет ссылки Twitter/X, Instagram, TikTok, Reddit на фикс-домены для прямого предпросмотра."_q, u"Replaces Twitter/X, Instagram, TikTok and Reddit links with fixer domains for inline previews."_q),
			st::boxDividerLabel),
		st::settingsCheckboxPadding);

	// Toggle: Clean URLs
	AddToggle(
		box,
		Wicked::Tr(u"Убирать метки отслеживания"_q, u"Remove tracking parameters"_q),
		Config::CleanUrlsValue(),
		Config::SetCleanUrls);

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Удаляет отслеживающие параметры (?utm_*, fbclid, si, igshid, ref) из отправляемых ссылок."_q, u"Removes tracking parameters (?utm_*, fbclid, si, igshid, ref) from links you send."_q),
			st::boxDividerLabel),
		st::settingsCheckboxPadding);

	AddHeading(box, Wicked::Tr(u"Чаты и плеер"_q, u"Chats and player"_q));

	AddToggle(
		box,
		Wicked::Tr(u"День недели в датах сообщений"_q, u"Weekday in message dates"_q),
		Config::ShowWeekdayInDateValue(),
		Config::SetShowWeekdayInDate);
	AddToggle(
		box,
		Wicked::Tr(u"Скрывать стрелку пересылки"_q, u"Hide forward arrow"_q),
		Config::HideShareButtonValue(),
		Config::SetHideShareButton);
	AddToggle(
		box,
		Wicked::Tr(u"Скрывать приветственный стикер"_q, u"Hide greeting sticker"_q),
		Config::DisableGreetingStickerValue(),
		Config::SetDisableGreetingSticker);
	AddDescription(box, Wicked::Tr(u"Эти три изменения оформления полностью применяются после перезапуска приложения. Пересылка через контекстное меню остаётся доступной."_q, u"These three appearance changes fully apply after restarting the app. Forwarding from the context menu stays available."_q));

	// Toggle: Lyrics in Player
	AddToggle(
		box,
		Wicked::Tr(u"Тексты песен в плеере"_q, u"Lyrics in the player"_q),
		Config::LyricsInPlayerValue(),
		Config::SetLyricsInPlayer);

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Отображает кнопку просмотра синхронизированных текстов песен и караоке из базы LRCLIB в плеере аудио и контекстном меню."_q, u"Shows a button for synced lyrics from LRCLIB in the audio player and the context menu."_q),
			st::boxDividerLabel),
		st::settingsCheckboxPadding);

	// Toggle: Zalgo Filter
	AddToggle(
		box,
		Wicked::Tr(u"Фильтровать искажения текста"_q, u"Filter glitched text"_q),
		Config::FilterZalgoValue(),
		Config::SetFilterZalgo);

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Срезает избыточные комбинирующие диакритические знаки и скрытые символы инверсии направления текста."_q, u"Strips excessive combining diacritics and hidden text direction override characters."_q),
			st::boxDividerLabel),
		st::settingsCheckboxPadding);

	// Toggle: Show Seconds in Time
	AddToggle(
		box,
		Wicked::Tr(u"Секунды во времени сообщений"_q, u"Seconds in message time"_q),
		Config::ShowSecondsInTimeValue(),
		Config::SetShowSecondsInTime);

	AddHeading(box, Wicked::Tr(u"Профили и аккаунты"_q, u"Profiles and accounts"_q));

	// Toggle: Custom Badges
	AddToggle(
		box,
		Wicked::Tr(u"Бейджи разработчиков"_q, u"Developer badges"_q),
		Config::CustomBadgesEnabledValue(),
		Config::SetCustomBadgesEnabled);

	// Toggle: Registration Date
	AddToggle(
		box,
		Wicked::Tr(u"Дата регистрации в профиле"_q, u"Registration date in profile"_q),
		Config::ShowRegistrationDateValue(),
		Config::SetShowRegistrationDate);

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Показывает оценочную дату регистрации пользователя в Telegram на основе алгоритма интерполяции ID."_q, u"Shows an estimated Telegram registration date based on user ID interpolation."_q),
			st::boxDividerLabel),
		st::settingsCheckboxPadding);

	// Toggle: Real Name Cache
	AddToggle(
		box,
		Wicked::Tr(u"Сохранять исходные имена"_q, u"Keep original names"_q),
		Config::ShowOriginalNameValue(),
		Config::SetShowOriginalName);

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Сохраняет изначальные имена пользователей и отображает их, если собеседник сменил имя или был переименован."_q, u"Remembers original user names and shows them if a contact changes or was renamed."_q),
			st::boxDividerLabel),
		st::settingsCheckboxPadding);

	// Toggle: Unlimited Accounts
	AddToggle(
		box,
		Wicked::Tr(u"До 100 аккаунтов"_q, u"Up to 100 accounts"_q),
		Config::UnlimitedAccountsValue(),
		Config::SetUnlimitedAccounts);

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Позволяет подключить до 100 аккаунтов без подписки Telegram Premium."_q, u"Lets you add up to 100 accounts without Telegram Premium."_q),
			st::boxDividerLabel),
		st::settingsCheckboxPadding);
}

void VaultBox(not_null<Ui::GenericBox*> box) {
	PrepareSection(box, Wicked::Tr(u"Хранилище медиа"_q, u"Media storage"_q));

	// Toggle: Auto-Vault
	AddToggle(
		box,
		Wicked::Tr(u"Автосохранение медиа"_q, u"Auto-save media"_q),
		Config::AutoVaultMediaValue(),
		Config::SetAutoVaultMedia);

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Сохраняет загруженные входящие медиа в отдельную папку на диске. Не запускает скачивание и не сохраняет одноразовые медиа. Файлы хранилища не зашифрованы."_q, u"Saves downloaded incoming media to a separate folder on disk. It doesn't start downloads or keep view-once media. Stored files are not encrypted."_q),
			st::boxDividerLabel),
		st::settingsCheckboxPadding);

	AddHeading(box, Wicked::Tr(u"Откуда сохранять"_q, u"Save from"_q));
	AddToggle(box, Wicked::Tr(u"Личные сообщения"_q, u"Private chats"_q), Config::VaultSavePrivateValue(), Config::SetVaultSavePrivate);
	AddToggle(box, Wicked::Tr(u"Группы"_q, u"Groups"_q), Config::VaultSaveGroupsValue(), Config::SetVaultSaveGroups);
	AddToggle(box, Wicked::Tr(u"Каналы"_q, u"Channels"_q), Config::VaultSaveChannelsValue(), Config::SetVaultSaveChannels);
	AddToggle(box, Wicked::Tr(u"Боты"_q, u"Bots"_q), Config::VaultSaveBotsValue(), Config::SetVaultSaveBots);
	AddToggle(box, Wicked::Tr(u"Архивные чаты"_q, u"Archived chats"_q), Config::VaultSaveArchivedValue(), Config::SetVaultSaveArchived);

	AddHeading(box, Wicked::Tr(u"Типы медиа"_q, u"Media types"_q));
	AddToggle(box, Wicked::Tr(u"Фотографии"_q, u"Photos"_q), Config::VaultSavePhotosValue(), Config::SetVaultSavePhotos);
	AddToggle(box, Wicked::Tr(u"Видео и GIF"_q, u"Videos and GIFs"_q), Config::VaultSaveVideosValue(), Config::SetVaultSaveVideos);
	AddToggle(box, Wicked::Tr(u"Голосовые и кружочки"_q, u"Voice and video messages"_q), Config::VaultSaveVoiceValue(), Config::SetVaultSaveVoice);
	AddToggle(box, Wicked::Tr(u"Документы и музыка"_q, u"Documents and music"_q), Config::VaultSaveFilesValue(), Config::SetVaultSaveFiles);

	AddHeading(box, Wicked::Tr(u"Лимиты и автоочистка"_q, u"Limits and auto-cleanup"_q));
	AddValueChoice(box, Wicked::Tr(u"Размер файла"_q, u"File size"_q), Wicked::Tr(u"МБ"_q, u"MB"_q), { 0, 5, 25, 100, 500 },
		Config::VaultMaxFileMbValue(), Config::VaultMaxFileMb, Config::SetVaultMaxFileMb);
	AddValueChoice(box, Wicked::Tr(u"Срок хранения"_q, u"Keep for"_q), Wicked::Tr(u"дней"_q, u"days"_q), { 0, 7, 30, 90, 365 },
		Config::VaultTtlDaysValue(), Config::VaultTtlDays, Config::SetVaultTtlDays);
	AddValueChoice(box, Wicked::Tr(u"Размер хранилища"_q, u"Storage size"_q), Wicked::Tr(u"ГБ"_q, u"GB"_q), { 0, 1, 5, 10, 50 },
		Config::VaultMaxSizeGbValue(), Config::VaultMaxSizeGb, Config::SetVaultMaxSizeGb);
	AddDescription(box, Wicked::Tr(u"Автоочистка выполняется при сохранении медиа, не чаще раза в минуту. Защитить медиа выбранного чата можно в его контекстном меню. Защищённые файлы могут превышать лимит места."_q, u"Cleanup runs when media is saved, at most once a minute. Protect a chat's media from its context menu. Protected files may exceed the size limit."_q));

	const auto formatStats = [] {
		const auto stats = Vault::GetStats();
		const auto mb = double(stats.bytes) / (1024.0 * 1024.0);
		return QString(Wicked::Tr(u"Изолированных файлов: %1 (%2 МБ)"_q, u"Isolated files: %1 (%2 MB)"_q))
			.arg(stats.count)
			.arg(QString::number(mb, 'f', 2));
	};

	const auto vaultStatsLabel = box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			formatStats(),
			st::boxLabel),
		st::settingsCheckboxPadding);

	const auto rotateBtn = box->addRow(
		object_ptr<Ui::SettingsButton>(
			box,
			rpl::single(Wicked::Tr(u"Очистить старые файлы"_q, u"Clean up old files"_q)),
			st::settingsButtonNoIcon),
		QMargins());

	rotateBtn->setClickedCallback([=] {
		const auto res = Vault::Rotate(Config::VaultTtlDays(), Config::VaultMaxSizeGb());
		vaultStatsLabel->setText(formatStats());
		const auto freedMb = double(res.freedBytes) / (1024.0 * 1024.0);
		Ui::Toast::Show(QString(Wicked::Tr(u"Очистка завершена: удалено %1 файлов (%2 МБ)"_q, u"Cleanup finished: %1 files deleted (%2 MB)"_q))
			.arg(res.deletedCount)
			.arg(QString::number(freedMb, 'f', 2)));
	});

	const auto clearBtn = box->addRow(
		object_ptr<Ui::SettingsButton>(
			box,
			rpl::single(Wicked::Tr(u"Удалить все файлы хранилища"_q, u"Delete all stored files"_q)),
			st::settingsAttentionButton),
		QMargins());

	clearBtn->setClickedCallback([=] {
		box->getDelegate()->show(Ui::MakeConfirmBox({
			.text = Wicked::Tr(u"Удалить все файлы из хранилища WickedGram, включая защищённые от автоочистки? Это действие нельзя отменить."_q, u"Delete all files in the WickedGram storage, including protected ones? This can't be undone."_q),
			.confirmed = [=, label = QPointer<Ui::FlatLabel>(vaultStatsLabel)](Fn<void()> close) {
				close();
				if (!label) {
					return;
				}
				const auto cleared = Vault::Clear();
				label->setText(formatStats());
				Ui::Toast::Show(cleared
					? Wicked::Tr(u"Хранилище медиа очищено"_q, u"Media storage cleared"_q)
					: Wicked::Tr(u"Некоторые файлы не удалось удалить"_q, u"Some files could not be deleted"_q));
			},
			.confirmText = tr::lng_box_delete(),
			.confirmStyle = &st::attentionBoxButton,
		}));
	});
}

void NetworkBox(not_null<Ui::GenericBox*> box) {
	PrepareSection(box, Wicked::Tr(u"Сеть и загрузки"_q, u"Network and downloads"_q));

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Многопоточный параллельный акселератор MTProto. Увеличивает количество одновременных соединений и размер буфера для максимальной скорости загрузки и выгрузки файлов."_q, u"Parallel MTProto accelerator. Uses more simultaneous connections and larger buffers for faster downloads and uploads."_q),
			st::boxDividerLabel),
		st::settingsCheckboxPadding);

	const auto formatSpeedLabel = [] {
		return QString(Wicked::Tr(u"Текущая скорость: ⬇ %1   ⬆ %2"_q, u"Current speed: ⬇ %1   ⬆ %2"_q))
			.arg(NetworkBoost::FormatSpeed(NetworkBoost::DownloadSpeedMBps()))
			.arg(NetworkBoost::FormatSpeed(NetworkBoost::UploadSpeedMBps()));
	};

	const auto speedLabel = box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			formatSpeedLabel(),
			st::boxLabel),
		st::settingsCheckboxPadding);

	const auto speedTimer = std::make_shared<base::Timer>([=] {
		speedLabel->setText(formatSpeedLabel());
	});
	speedTimer->callEach(1000);
	box->lifetime().add([speedTimer] {
		speedTimer->cancel();
	});

	// Download Boost Group
	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Скачивание"_q, u"Downloading"_q),
			st::boxLabel),
		st::settingsCheckboxPadding);

	const auto downloadGroup = std::make_shared<Ui::RadioenumGroup<NetworkBoostMode>>(
		Config::DownloadBoost());
	downloadGroup->setChangedCallback([=](NetworkBoostMode value) {
		Config::SetDownloadBoost(value);
	});

	box->addRow(
		object_ptr<Ui::Radioenum<NetworkBoostMode>>(
			box,
			downloadGroup,
			NetworkBoostMode::Off,
			Wicked::Tr(u"Стандартный · 1–4 потока"_q, u"Standard · 1–4 connections"_q),
			st::defaultBoxCheckbox),
		st::settingsCheckboxPadding);

	box->addRow(
		object_ptr<Ui::Radioenum<NetworkBoostMode>>(
			box,
			downloadGroup,
			NetworkBoostMode::Fast,
			Wicked::Tr(u"Быстрый · до 8 потоков"_q, u"Fast · up to 8 connections"_q),
			st::defaultBoxCheckbox),
		st::settingsCheckboxPadding);

	box->addRow(
		object_ptr<Ui::Radioenum<NetworkBoostMode>>(
			box,
			downloadGroup,
			NetworkBoostMode::Ultra,
			Wicked::Tr(u"Ультра · 8 потоков, буфер 8 МБ"_q, u"Ultra · 8 connections, 8 MB buffer"_q),
			st::defaultBoxCheckbox),
		st::settingsCheckboxPadding);

	// Upload Boost Group
	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Отправка файлов"_q, u"Uploading"_q),
			st::boxLabel),
		st::settingsCheckboxPadding);

	const auto uploadGroup = std::make_shared<Ui::RadioenumGroup<NetworkBoostMode>>(
		Config::UploadBoost());
	uploadGroup->setChangedCallback([=](NetworkBoostMode value) {
		Config::SetUploadBoost(value);
	});

	box->addRow(
		object_ptr<Ui::Radioenum<NetworkBoostMode>>(
			box,
			uploadGroup,
			NetworkBoostMode::Off,
			Wicked::Tr(u"Стандартный · 1–4 потока"_q, u"Standard · 1–4 connections"_q),
			st::defaultBoxCheckbox),
		st::settingsCheckboxPadding);

	box->addRow(
		object_ptr<Ui::Radioenum<NetworkBoostMode>>(
			box,
			uploadGroup,
			NetworkBoostMode::Fast,
			Wicked::Tr(u"Быстрый · до 6 потоков"_q, u"Fast · up to 6 connections"_q),
			st::defaultBoxCheckbox),
		st::settingsCheckboxPadding);

	box->addRow(
		object_ptr<Ui::Radioenum<NetworkBoostMode>>(
			box,
			uploadGroup,
			NetworkBoostMode::Ultra,
			Wicked::Tr(u"Ультра · до 8 потоков"_q, u"Ultra · up to 8 connections"_q),
			st::defaultBoxCheckbox),
		st::settingsCheckboxPadding);

	// Toggle: Adaptive File Size Aware
	AddToggle(
		box,
		Wicked::Tr(u"Учитывать размер файлов"_q, u"Adapt to file size"_q),
		Config::UploadBoostFileSizeAwareValue(),
		Config::SetUploadBoostFileSizeAware);

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Автоматически выбирает стандартную скорость для небольших файлов (<10 МБ) и максимальный разгон 8 потоков для тяжёлых файлов (>100 МБ)."_q, u"Uses the standard speed for small files (<10 MB) and the full 8-connection boost for large files (>100 MB)."_q),
			st::boxDividerLabel),
		st::settingsCheckboxPadding);
}

void BackupBox(not_null<Ui::GenericBox*> box) {
	PrepareSection(box, Wicked::Tr(u"Резервные копии"_q, u"Backups"_q));

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			Wicked::Tr(u"Позволяет экспортировать все настройки WickedGram в переносимый JSON-файл и восстанавливать их на любом ПК."_q, u"Export all WickedGram settings to a portable JSON file and restore them on any computer."_q),
			st::boxDividerLabel),
		st::settingsCheckboxPadding);

	const auto exportBackupBtn = box->addRow(
		object_ptr<Ui::SettingsButton>(
			box,
			rpl::single(Wicked::Tr(u"Сохранить резервную копию"_q, u"Save backup"_q)),
			st::settingsButtonNoIcon),
		QMargins());

	exportBackupBtn->setClickedCallback([=] {
		const auto path = BackupManager::ExportBackup();
		if (!path.isEmpty()) {
			Ui::Toast::Show(Wicked::Tr(u"Настройки экспортированы в tdata/backups/"_q, u"Settings exported to tdata/backups/"_q));
		} else {
			Ui::Toast::Show(Wicked::Tr(u"Ошибка экспорта настроек"_q, u"Could not export settings"_q));
		}
	});

	const auto importBackupBtn = box->addRow(
		object_ptr<Ui::SettingsButton>(
			box,
			rpl::single(Wicked::Tr(u"Восстановить последнюю копию"_q, u"Restore latest backup"_q)),
			st::settingsButtonNoIcon),
		QMargins());

	importBackupBtn->setClickedCallback([=] {
		QDir dir(BackupManager::DefaultBackupDirectory());
		const auto list = dir.entryInfoList(QStringList() << u"*.json"_q, QDir::Files, QDir::Time);
		if (list.isEmpty()) {
			Ui::Toast::Show(Wicked::Tr(u"Файлы резервных копий не найдены"_q, u"No backup files found"_q));
			return;
		}
		if (BackupManager::ImportBackup(list.first().absoluteFilePath())) {
			Ui::Toast::Show(Wicked::Tr(u"Настройки успешно восстановлены!"_q, u"Settings restored!"_q));
		} else {
			Ui::Toast::Show(Wicked::Tr(u"Не удалось загрузить файл резервной копии"_q, u"Could not load the backup file"_q));
		}
	});
}

void UpdatesBox(not_null<Ui::GenericBox*> box) {
	PrepareSection(box, Wicked::Tr(u"Обновления WickedGram"_q, u"WickedGram updates"_q));
	AddDescription(box, Wicked::Tr(u"WickedGram проверяет собственные обновления, загружает их и проверяет подпись. После загрузки нажмите «Перезапустить и обновить». Аккаунты и настройки сохранятся."_q, u"WickedGram checks for its own updates, downloads them and verifies the signature. After the download press \"Restart and update\". Accounts and settings are kept."_q));
	const auto checker = box->lifetime().make_state<Core::UpdateChecker>();
	const auto title = box->lifetime().make_state<rpl::variable<QString>>(
		checker->state() == Core::UpdateChecker::State::Ready
			? Wicked::Tr(u"Перезапустить и обновить"_q, u"Restart and update"_q)
			: Wicked::Tr(u"Проверить обновления"_q, u"Check for updates"_q));
	const auto status = box->addRow(
		object_ptr<Ui::FlatLabel>(box, Wicked::Tr(u"Обновления из канала WickedGram dev"_q, u"Updates from the WickedGram dev channel"_q), st::boxLabel),
		st::settingsCheckboxPadding);
	const auto check = box->addRow(
		object_ptr<Ui::SettingsButton>(box, title->value(), st::settingsButtonNoIcon),
		QMargins());
	check->setClickedCallback([=] {
		if (checker->state() == Core::UpdateChecker::State::Ready) {
			if (Core::checkReadyUpdate()) {
				Core::Restart();
			} else {
				status->setText(Wicked::Tr(u"Не удалось подготовить обновление"_q, u"Could not prepare the update"_q));
			}
		} else {
			Core::UpdateApplication();
		}
	});
	checker->checking() | rpl::on_next([=] {
		status->setText(Wicked::Tr(u"Проверяем новую версию WickedGram…"_q, u"Checking for a new WickedGram version…"_q));
	}, box->lifetime());
	checker->isLatest() | rpl::on_next([=] {
		status->setText(Wicked::Tr(u"Установлена последняя версия WickedGram"_q, u"You have the latest WickedGram version"_q));
	}, box->lifetime());
	checker->progress() | rpl::on_next([=](const Core::UpdateChecker::Progress &) {
		status->setText(Wicked::Tr(u"Загружаем обновление WickedGram…"_q, u"Downloading WickedGram update…"_q));
	}, box->lifetime());
	checker->ready() | rpl::on_next([=] {
		status->setText(Wicked::Tr(u"Обновление проверено и готово к установке"_q, u"Update verified and ready to install"_q));
		*title = Wicked::Tr(u"Перезапустить и обновить"_q, u"Restart and update"_q);
	}, box->lifetime());
	checker->failed() | rpl::on_next([=] {
		status->setText(Wicked::Tr(u"Не удалось проверить или загрузить обновление. Попробуйте позже."_q, u"Could not check or download the update. Try again later."_q));
	}, box->lifetime());
	const auto releases = box->addRow(
		object_ptr<Ui::SettingsButton>(
			box,
			rpl::single(Wicked::Tr(u"Релизы WickedGram"_q, u"WickedGram releases"_q)),
			st::settingsButtonNoIcon),
		QMargins());
	releases->setClickedCallback([] {
		UrlClickHandler::Open(u"https://github.com/W1ckeddamn/WickedGram/releases"_q);
	});
	const auto builds = box->addRow(
		object_ptr<Ui::SettingsButton>(
			box,
			rpl::single(Wicked::Tr(u"Тестовые сборки"_q, u"Test builds"_q)),
			st::settingsButtonNoIcon),
		QMargins());
	builds->setClickedCallback([] {
		UrlClickHandler::Open(u"https://github.com/W1ckeddamn/WickedGram/actions/workflows/build-and-release.yml?query=branch%3Adev"_q);
	});
}

void AddNavigation(
		not_null<Ui::GenericBox*> box,
		const QString &title,
		const QString &description,
		const style::icon &icon,
		Fn<void(not_null<Ui::GenericBox*>)> build) {
	const auto button = box->addRow(
		Settings::CreateButtonWithIcon(
			box,
			rpl::single(title),
			st::settingsButton,
			{ .icon = &icon, .type = Settings::IconType::Simple }),
		QMargins());
	button->setClickedCallback([=] {
		box->getDelegate()->show(Box(build));
	});
	box->addRow(
		object_ptr<Ui::FlatLabel>(box, description, st::boxDividerLabel),
		{ st::settingsButton.padding.left(), 0,
			st::settingsButton.padding.right(),
			st::settingsCheckboxPadding.bottom() });
}

} // namespace

void SettingsBox(not_null<Ui::GenericBox*> box) {
	box->setTitle(u"WickedGram"_q);
	box->setWidth(st::boxWideWidth);
	AddDescription(box, Wicked::Tr(u"Настройте мессенджер под себя. Все изменения сохраняются автоматически."_q, u"Tune the messenger to your liking. All changes are saved automatically."_q));
	box->addSkip(st::defaultSubsectionTitlePadding.top());

	AddNavigation(
		box,
		Wicked::Tr(u"Приватность и защита"_q, u"Privacy and protection"_q),
		Wicked::Tr(u"Невидимка, сообщения и режим стримера"_q, u"Ghost mode, messages and streamer mode"_q),
		st::menuIconStealth,
		PrivacyBox);

	AddNavigation(
		box,
		Wicked::Tr(u"Интерфейс и удобство"_q, u"Interface and convenience"_q),
		Wicked::Tr(u"Ссылки, плеер, профили и аккаунты"_q, u"Links, player, profiles and accounts"_q),
		st::menuIconPalette,
		InterfaceBox);

	AddNavigation(
		box,
		Wicked::Tr(u"Хранилище медиа"_q, u"Media storage"_q),
		Wicked::Tr(u"Автосохранение файлов и управление местом"_q, u"Automatic file saving and disk space"_q),
		st::menuIconArchive,
		VaultBox);

	AddNavigation(
		box,
		Wicked::Tr(u"Сеть и загрузки"_q, u"Network and downloads"_q),
		Wicked::Tr(u"Режимы ускорения и текущая скорость"_q, u"Boost modes and current speed"_q),
		st::menuIconDownload,
		NetworkBox);

	AddNavigation(
		box,
		Wicked::Tr(u"Резервные копии"_q, u"Backups"_q),
		Wicked::Tr(u"Перенос и восстановление настроек"_q, u"Move and restore settings"_q),
		st::menuIconRestore,
		BackupBox);

	AddNavigation(
		box,
		Wicked::Tr(u"Обновления WickedGram"_q, u"WickedGram updates"_q),
		Wicked::Tr(u"Релизы и тестовые сборки на GitHub"_q, u"Releases and test builds on GitHub"_q),
		st::menuIconRestore,
		UpdatesBox);

	box->addButton(tr::lng_close(), [=] {
		box->closeBox();
	});
}

} // namespace Wicked
