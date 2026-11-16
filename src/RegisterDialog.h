#pragma once

#include "Database.h"

#include <QDialog>
#include <QLabel>
#include <QLineEdit>

// Sign-up form. From the login window it makes a customer account,
// from the admin's "Add admin" button it makes an admin account.
class RegisterDialog : public QDialog {
    Q_OBJECT

public:
    RegisterDialog(Database* db, bool makeAdmin, QWidget* parent);
    QString username() const { return m_username->text().trimmed(); }

private slots:
    void submit();

private:
    Database* m_db;
    bool m_makeAdmin;
    QLineEdit* m_username;
    QLineEdit* m_fullName;
    QLineEdit* m_email;
    QLineEdit* m_password;
    QLineEdit* m_confirm;
    QLabel* m_message;
};
