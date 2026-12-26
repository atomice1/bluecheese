#ifndef STOCKFISHAIPLAYER_H
#define STOCKFISHAIPLAYER_H

#include <QProcess>
#include <QString>
#include "aiplayer.h"

class StockfishAiPlayer : public AiPlayer
{
    Q_OBJECT
public:
    StockfishAiPlayer(Chessboard::Colour colour, const QString& stockfishPath, QObject *parent);
    ~StockfishAiPlayer();
    // Checks whether the engine can be used, without emitting any signals.
    // Sets error if it can't.
    static bool check(const QString& stockfishPath, Error *error);
    void start(const Chessboard::BoardState& state) override;
    void promotionRequired() override;
    void cancel() override;
    void setStrength(int elo) override;
    void startAssistance(const Chessboard::BoardState& state) override;
    void setAssistanceLevel(int level) override;
private slots:
    void readyReadFromEngine();
private:
    static constexpr int DefaultTimeout = 30000; // ms

    bool initialize(int timeout = DefaultTimeout);
    void sendCommand(const QByteArray& command);
    QByteArray waitForResponse(const QByteArray& response, int timeout = DefaultTimeout);
    void processResponse(const QByteArray& response);
    void nextAssistance();

    QProcess *m_process {};
    QString m_stockfishPath;
    Chessboard::BoardState m_board;
    QList<QPair<Chessboard::Square, Chessboard::Square> > m_sortedMoves;
    QList<Chessboard::AssistanceColour> m_assistanceColours;
    QByteArray m_currentMove;
    QByteArray m_bestMove;
    int m_elo { 1000 };
    int m_assistanceLevel {1};
    int m_timePerMove;
    int m_currentScore;
    bool m_initialized {};
    bool m_waitingForResponse {};
    bool m_assistanceMode {};
};

#endif // STOCKFISHAIPLAYER_H
