#pragma once

#include <QJsonObject>
#include <QString>

// Everything the windows ask the database goes through call().
// They send an action name + a JSON request, and get a JSON answer back:
//   {"status": "ok", "data": ...}
//   {"status": "error", "message": "..."}
class Database {
public:
    bool connect(QString& error);
    QJsonObject call(const QString& action, QJsonObject request = {});

    void logOut() { m_userId = 0; m_role.clear(); }
    bool isAdmin() const { return m_role == "admin"; }

    static bool ok(const QJsonObject& response) { return response["status"] == "ok"; }

private:
    int m_userId = 0;  // 0 = nobody is logged in
    QString m_role;
};
