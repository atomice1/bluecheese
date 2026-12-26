/*
 * bluecheese
 * Copyright (C) 2026 Chris January
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <QFile>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "applicationfacade.h"
#include "chessboard.h"

using namespace Chessboard;

// Tests the choice between the Stockfish and built-in AI engines.
class TestAiEngine : public QObject
{
    Q_OBJECT
private:
    QTemporaryDir m_dir;

    QString missingPath() const { return m_dir.filePath("missing"); }
    QString brokenPath() const { return m_dir.filePath("broken"); }
    QString fakePath() const { return m_dir.filePath("fake"); }

    static void writeScript(const QString& path, const QByteArray& script)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("#!/bin/sh\n" + script);
        file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    }
    static void setStockfishPath(const QString& path)
    {
        QSettings().setValue("stockfish/path", path);
    }
    static QString savedEngine()
    {
        return QSettings().value("ai/engine").toString();
    }

private slots:
    void initTestCase()
    {
        // Don't use the real settings.
        QVERIFY(m_dir.isValid());
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_dir.path());
#ifdef Q_OS_WIN
        QSKIP("The fake engines are shell scripts");
#endif
        writeScript(brokenPath(), "exit 1\n");
        // Always plays e7e5.
        writeScript(fakePath(),
                    "while read command rest; do case $command in\n"
                    "uci) echo uciok;; isready) echo readyok;; go) echo bestmove e7e5;; quit) exit;;\n"
                    "esac; done\n");
    }
    void init()
    {
        QSettings().clear();
    }

    void firstStartup_data()
    {
        QTest::addColumn<QString>("path");
        QTest::addColumn<AiEngine>("aiEngine");
        QTest::newRow("available") << fakePath() << AiEngine::Stockfish;
        QTest::newRow("missing") << missingPath() << AiEngine::BuiltIn;
        QTest::newRow("broken") << brokenPath() << AiEngine::BuiltIn;
    }
    void firstStartup()
    {
        QFETCH(QString, path);
        QFETCH(AiEngine, aiEngine);
        setStockfishPath(path);
        {
            ApplicationFacade facade;
            QSignalSpy errorSpy(&facade, &ApplicationFacade::error);
            QSignalSpy needsConfigureSpy(&facade, &ApplicationFacade::engineNeedsConfigure);
            facade.chooseInitialAiEngine();
            QCOMPARE(facade.aiEngine(), aiEngine);
            QTest::qWait(100);
            QCOMPARE(errorSpy.count(), 0);
            QCOMPARE(needsConfigureSpy.count(), 0);
        }
        // The choice is only made once.
        setStockfishPath(aiEngine == AiEngine::Stockfish ? missingPath() : fakePath());
        ApplicationFacade facade;
        facade.chooseInitialAiEngine();
        QCOMPARE(facade.aiEngine(), aiEngine);
    }

    void checkStockfish()
    {
        setStockfishPath(missingPath());
        ApplicationFacade facade;
        facade.chooseInitialAiEngine();
        QCOMPARE(facade.aiEngine(), AiEngine::BuiltIn);
        QSignalSpy needsConfigureSpy(&facade, &ApplicationFacade::engineNeedsConfigure);
        QVERIFY(!facade.checkStockfish());
        QCOMPARE(needsConfigureSpy.count(), 1);
        QCOMPARE(needsConfigureSpy.first()[1].toString(), missingPath());
        // Another path that doesn't work is reported as well, but not saved.
        facade.configureEngine(brokenPath());
        QCOMPARE(needsConfigureSpy.count(), 2);
        QCOMPARE(QSettings().value("stockfish/path").toString(), missingPath());
        facade.configureEngine(fakePath());
        QCOMPARE(needsConfigureSpy.count(), 2);
        QCOMPARE(QSettings().value("stockfish/path").toString(), fakePath());
        QVERIFY(facade.checkStockfish());
        // It is not used until the next game.
        QCOMPARE(facade.aiEngine(), AiEngine::BuiltIn);
        QSignalSpy aiEngineChangedSpy(&facade, &ApplicationFacade::aiEngineChanged);
        facade.requestNewGameWithAiEngine(GameOptions(), AiEngine::Stockfish);
        QCOMPARE(aiEngineChangedSpy.count(), 1);
        QCOMPARE(savedEngine(), QLatin1String("stockfish"));
        facade.requestNewGameWithAiEngine(GameOptions(), AiEngine::BuiltIn);
        QCOMPARE(aiEngineChangedSpy.count(), 2);
        QCOMPARE(savedEngine(), QLatin1String("built-in"));
    }

    void play_data()
    {
        QTest::addColumn<AiEngine>("aiEngine");
        QTest::newRow("stockfish") << AiEngine::Stockfish;
        QTest::newRow("built-in") << AiEngine::BuiltIn;
    }
    void play()
    {
        QFETCH(AiEngine, aiEngine);
        setStockfishPath(fakePath());
        ApplicationFacade facade;
        QSignalSpy errorSpy(&facade, &ApplicationFacade::error);
        GameOptions gameOptions;
        gameOptions.white.playerLocation = PlayerLocation::LocalApp;
        gameOptions.black.playerType = PlayerType::Ai;
        gameOptions.black.playerLocation = PlayerLocation::LocalApp;
        facade.requestNewGameWithAiEngine(gameOptions, aiEngine);
        QSignalSpy activeColourChangedSpy(&facade, &ApplicationFacade::activeColourChanged);
        facade.requestMove(1, 4, 3, 4);
        QTRY_COMPARE_WITH_TIMEOUT(activeColourChangedSpy.count(), 2, 20000);
        QCOMPARE(activeColourChangedSpy.last()[0].value<Colour>(), Colour::White);
        QCOMPARE(errorSpy.count(), 0);
    }

    // The engine might be removed after it has been chosen.
    void stockfishDisappears()
    {
        QSettings().setValue("ai/engine", "stockfish");
        setStockfishPath(missingPath());
        ApplicationFacade facade;
        facade.chooseInitialAiEngine();
        QCOMPARE(facade.aiEngine(), AiEngine::Stockfish);
        QSignalSpy needsConfigureSpy(&facade, &ApplicationFacade::engineNeedsConfigure);
        QSignalSpy activeColourChangedSpy(&facade, &ApplicationFacade::activeColourChanged);
        GameOptions gameOptions;
        gameOptions.white.playerType = PlayerType::Ai;
        gameOptions.white.playerLocation = PlayerLocation::LocalApp;
        facade.requestNewGameWithAiEngine(gameOptions, AiEngine::Stockfish);
        QTRY_COMPARE(needsConfigureSpy.count(), 1);
        QTest::qWait(100);
        QCOMPARE(needsConfigureSpy.count(), 1);
    }
};

QTEST_MAIN(TestAiEngine)

#include "tst_aiengine.moc"
