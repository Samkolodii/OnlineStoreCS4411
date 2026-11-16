#pragma once

#include "Database.h"

#include <QDialog>
#include <QLabel>
#include <QLineEdit>

// Lets the logged-in user see and change their own account details.
class AccountDialog : public QDialog {
    Q_OBJECT

public:
    AccountDialog(Database* db, QWidget* parent);

private slots:
    void save();

private:
    Database* m_db;
    QLineEdit* m_username;
    QLineEdit* m_fullName;
    QLineEdit* m_email;
    QLabel* m_role;
    QLineEdit* m_newPassword;
    QLineEdit* m_currentPassword;
    QLabel* m_message;
};
