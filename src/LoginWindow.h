#pragma once

#include "Database.h"

#include <QLabel>
#include <QLineEdit>
#include <QWidget>

// First window you see. Log in to open the store, or create a customer account.
// It also owns the database connection that every other window uses.
class LoginWindow : public QWidget {
    Q_OBJECT

public:
    LoginWindow();

private slots:
    void logIn();
    void openRegister();

private:
    Database m_db;
    QLineEdit* m_username;
    QLineEdit* m_password;
    QLabel* m_message;
};
