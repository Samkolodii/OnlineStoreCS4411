#include "LoginWindow.h"

#include "RegisterDialog.h"
#include "StoreWindow.h"

#include <QFormLayout>
#include <QPushButton>

LoginWindow::LoginWindow()
{
    setWindowTitle("Online Store - Login");
    setMinimumWidth(320);

    m_username = new QLineEdit;
    m_password = new QLineEdit;
    m_password->setEchoMode(QLineEdit::Password);
    m_message = new QLabel;

    QPushButton* loginButton = new QPushButton("Log in");
    QPushButton* registerButton = new QPushButton("Create an account");

    QFormLayout* layout = new QFormLayout(this);
    layout->addRow("Username", m_username);
    layout->addRow("Password", m_password);
    layout->addRow(loginButton);
    layout->addRow(registerButton);
    layout->addRow(m_message);

    connect(loginButton, &QPushButton::clicked, this, &LoginWindow::logIn);
    connect(m_password, &QLineEdit::returnPressed, this, &LoginWindow::logIn);
    connect(registerButton, &QPushButton::clicked, this, &LoginWindow::openRegister);

    if (!m_db.connect()) {
        m_message->setText("Cannot connect to the database:\n" + m_db.lastError());
        loginButton->setEnabled(false);
        registerButton->setEnabled(false);
    }
}

void LoginWindow::logIn()
{
    if (!m_db.logIn(m_username->text().trimmed(), m_password->text())) {
        m_message->setText(m_db.lastError());
        return;
    }
    m_password->clear();
    m_message->clear();

    // open the store and hide this window (logging out shows it again)
    StoreWindow* store = new StoreWindow(&m_db, this);
    store->show();
    hide();
}

void LoginWindow::openRegister()
{
    RegisterDialog dialog(&m_db, false, this);
    if (dialog.exec() == QDialog::Accepted) {
        m_username->setText(dialog.username());
        m_password->clear();
        m_message->setText("Account created. You can log in now.");
    }
}
