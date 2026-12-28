// SPDX-FileCopyrightText: 2026 PlankNotify contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "notifications.h"
#include "translations.h"

#include <KAboutData>
#include <KLocalizedQmlContext>
#include <KLocalizedString>

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>

using namespace Qt::StringLiterals;

int main(int argc, char *argv[])
{
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        qputenv("QT_QUICK_CONTROLS_STYLE", "org.kde.desktop");
    }

    QGuiApplication application(argc, argv);

    KLocalizedString::setApplicationDomain("planknotify");
    // Dropped-in translations and the chosen language, before anything is translated
    Translations::setup("planknotify");
    KAboutData aboutData(u"planknotify"_s,
                         i18n("PlankNotify"),
                         QStringLiteral(PROJECT_VERSION),
                         i18n("Shows notifications on the TV in Plasma Bigscreen"),
                         KAboutLicense::GPL_V2,
                         i18n("© 2026 PlankNotify contributors"),
                         i18n("Not made by KDE."),
                         u"https://github.com/plankstream/planknotify"_s);
    aboutData.setBugAddress("https://github.com/plankstream/planknotify/issues");
    aboutData.setLicense(KAboutLicense::GPL_V2, KAboutLicense::OrLaterVersions);
    aboutData.setDesktopFileName(u"io.github.plankstream.PlankNotify"_s);
    KAboutData::setApplicationData(aboutData);
    QGuiApplication::setWindowIcon(QIcon::fromTheme(u"io.github.plankstream.PlankNotify"_s, QIcon(u":/io.github.plankstream.PlankNotify.svg"_s)));

    QCommandLineParser parser;
    aboutData.setupCommandLine(&parser);
    const QCommandLineOption background(u"background"_s, i18n("Run in the background, showing notifications"));
    parser.addOption(background);
    const QCommandLineOption anySession(u"any-session"_s, i18n("Also outside Plasma Bigscreen, when nothing else shows notifications"));
    parser.addOption(anySession);
    parser.process(application);
    aboutData.processCommandLine(&parser);

    QQmlApplicationEngine engine;
    KLocalization::setupLocalizedContext(&engine);
    if (parser.isSet(background)) {
        // Plasma's desktop shows notifications itself; this is for Plasma Bigscreen
        if (!qEnvironmentVariable("PLASMA_PLATFORM").contains(u"mediacenter"_s) && !parser.isSet(anySession)) {
            return 0;
        }
        if (!Notifications::instance()->listen()) {
            qWarning("Something else shows notifications already");
            return 0;
        }
        // No window until a notification comes, so closing nothing mustn't end it
        application.setQuitOnLastWindowClosed(false);
        engine.addImageProvider(u"planknotify"_s, new NotificationImages);
        engine.loadFromModule("io.github.plankstream.planknotify", "Cards");
    } else {
        engine.loadFromModule("io.github.plankstream.planknotify", "Main");
    }

    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    return application.exec();
}
