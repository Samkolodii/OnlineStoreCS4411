#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QString>

// All the SQL in the app is in this class.
// The windows get their data back as JSON (QJsonObject / QJsonArray).
// If a function returns false, lastError() says what went wrong.
class Database {
public:
    bool connect();
    QString lastError() const { return m_error; }

    // logging in and out
    bool logIn(const QString& username, const QString& password);
    void logOut();
    bool isAdmin() const { return m_role == "admin"; }

    // accounts
    bool createAccount(const QString& username, const QString& fullName, const QString& email,
                       const QString& password, const QString& role);
    QJsonObject account();
    bool updateAccount(const QString& username, const QString& fullName, const QString& email,
                       const QString& newPassword, const QString& currentPassword);

    // products
    QJsonArray products(const QString& search);
    bool saveProduct(const QJsonObject& product);
    bool deleteProduct(int productId);

    // the customer's cart
    QJsonArray cart();
    bool addToCart(int productId, int quantity);
    bool removeFromCart(int productId);
    bool checkout();

private:
    bool usernameTaken(const QString& username, int ignoreUserId);

    QString m_error;
    int m_userId = 0;  // 0 = nobody is logged in
    QString m_role;
};
